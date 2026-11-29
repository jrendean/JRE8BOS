[CmdletBinding()]
param([Parameter(Mandatory=$true)][ValidateSet('6502','z80')][string]$Machine,[string]$OutDir='output',[switch]$FrontendOnly,[switch]$InputDiagnostics,
      [string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{''}))
. (Join-Path $PSScriptRoot 'toolchain.ps1')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot -Parent
$outputRoot=if([IO.Path]::IsPathRooted($OutDir)){$OutDir}else{Join-Path $repoRoot $OutDir}
$out=Join-Path $outputRoot $Machine
$work=Join-Path $out 'basic-build'
New-Item -ItemType Directory -Force -Path $work | Out-Null
function CheckExit([string]$step) { if($LASTEXITCODE -ne 0) { throw "BASIC build failed: $step" } }
function Address([string]$map,[string]$symbol) {
    if($Machine -eq '6502') { $pattern='(?m)(?:^|\s)'+[regex]::Escape($symbol)+'\s+([0-9A-F]{6})\s' }
    else { $pattern='(?m)^'+[regex]::Escape($symbol)+'\s*= \$([0-9A-F]+)' }
    $match=[regex]::Match($map,$pattern)
    if(!$match.Success) { throw "Missing map symbol: $symbol" }
    return [Convert]::ToInt32($match.Groups[1].Value,16)
}
function Build([string]$name,[string[]]$sources,[string[]]$defines,[bool]$fixedImage) {
    $binary=Join-Path $work "$name.bin"; $map=Join-Path $work "$name.map"
    if($Machine -eq '6502') {
        $config=Join-Path $work "$name.cfg"
        $layout=Get-Content (Join-Path $repoRoot 'src/platform/6502/app/transient.cfg') -Raw
        if(!$fixedImage) {
            $layout=$layout.Replace('start=$2D00, size=$5200','start=$4200, size=$3B00')
            $layout=$layout.Replace('STARTUP:  load=RAM, type=ro;','STARTUP:  load=RAM, type=ro, optional=yes;')
        }
        [IO.File]::WriteAllText($config,$layout,[Text.Encoding]::ASCII)
        $arguments=@('--cpu','65C02','-t','none','-Os','-D_6502','-DJRE8BOS_APP','-Isrc/include','-Isrc/apps')+$defines+$sources+@('-C',$config,'-m',$map,'-vm','-o',$binary)
        & (Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command cl65) @arguments; CheckExit $name
        $text=Get-Content -LiteralPath $map -Raw
        $bss=Address $text '__BSS_RUN__'; $bssSize=Address $text '__BSS_SIZE__'
    } else {
        $memory=Join-Path $work "$name-memory.asm"
        $layout=(Get-Content (Join-Path $repoRoot 'src/platform/z80/app/transient_memory.asm') -Raw) -replace '(?im)^org 0x7800\r?\n',''
        $layout=$layout.Replace('section code_l_sdcc',"section code_l`r`nsection code_l_sdcc")
        if(!$fixedImage) { $layout=$layout.Replace('org 0x2D00','org 0x4200') }
        [IO.File]::WriteAllText($memory,$layout,[Text.Encoding]::ASCII)
        $arguments=@('+z80','--no-crt','-SO3','--opt-code-size','-D_Z80','-DJRE8BOS_APP','-Isrc/include','-Isrc/apps',$memory)+$defines+$sources+@('-bn',$binary,'-m')
        & (Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command zcc) @arguments; CheckExit $name
        $text=Get-Content -LiteralPath $map -Raw
        $bss=Address $text '__BSS_head'; $bssSize=(Address $text '__BSS_UNINITIALIZED_head')-$bss
    }
    $bytes=[IO.File]::ReadAllBytes($binary)
    $base=if($fixedImage){0x2D00}else{0x4200}; $limit=if($fixedImage){0x4000}else{0x7D00}
    if($Machine -eq 'z80') {
        if((Address $text '__tail') -gt $bss+$bssSize) { throw "$name has an initialized section after BSS; declare it before BSS in the private linker layout" }
        # z80asm includes contiguous zero BSS in a raw binary. It is initialized
        # by startup/loader, not carried in the executable payload.
        if($bss-$base -gt $bytes.Length) { throw 'Incomplete Z80 image' }
        $bytes=[byte[]]$bytes[0..($bss-$base-1)]
        [IO.File]::WriteAllBytes($binary,$bytes)
    }
    if($bytes.Length+$base -gt $limit -or $bss+$bssSize -gt $limit) { throw "$name exceeds its private memory region (end $($bss+$bssSize), limit $limit)" }
    if($fixedImage) {
        if($bss+$bssSize -gt 0x4000) { throw 'BASIC transfer buffers overlap the mapped bank window' }
        Copy-Item -LiteralPath $binary -Destination (Join-Path $out 'BASIC.COM')
        Copy-Item -LiteralPath $map -Destination (Join-Path $out 'BASIC.map')
    } else {
        $entry=Address $text '_app_overlay_api'
        if($entry -lt $base -or $entry -ge $base+$bytes.Length) { throw 'Overlay API outside image' }
        $kind=if($name -eq 'BASIC'){1}elseif($name -eq 'BASICIO'){3}elseif($name -eq 'BASICSTR'){4}elseif($name -eq 'BASICMEM'){5}elseif($name -eq 'BASICCTL'){6}elseif($name -eq 'BASICDEV'){7}else{2}; $cpu=if($Machine -eq '6502'){1}else{2}
        $header=[byte[]](74,56,79,86,12,$cpu,$kind,0,0,0,0,0,0,0,0,0,0,0,0,0)
        $fields=@($base,$bytes.Length,$entry,$bss,$bssSize)
        for($i=0;$i -lt $fields.Count;$i++) { $header[8+$i*2]=[byte]($fields[$i] -band 255); $header[9+$i*2]=[byte](($fields[$i] -shr 8) -band 255) }
        $crc=0xFFFF
        foreach($byte in ([byte[]]($header[0..17]+$bytes))) {
            $crc=$crc -bxor ([int]$byte -shl 8)
            for($bit=0;$bit -lt 8;$bit++) {
                $mask=if($crc -band 0x8000){0x1021}else{0}
                $crc=(($crc -shl 1) -bxor $mask) -band 0xFFFF
            }
        }
        $header[18]=[byte]($crc -band 255); $header[19]=[byte](($crc -shr 8) -band 255)
        [IO.File]::WriteAllBytes((Join-Path $out "$name.OVL"),[byte[]]($header+$bytes))
    }
    Write-Output ('{0} {1}: image {2}, BSS {3}, end ${4:X4}, region limit ${5:X4}' -f $Machine,$name,$bytes.Length,$bssSize,($bss+$bssSize),$limit)
}
$syscall=if($Machine -eq '6502'){'src/platform/6502/app/app_syscall.s'}else{'src/platform/z80/app/app_syscall.asm'}
$startup=if($Machine -eq '6502'){'src/platform/6502/app/transient_start.s'}else{'src/platform/z80/app/transient_start.asm'}
$io=if($Machine -eq 'z80'){@('src/platform/z80/common/io_z80.asm')}else{@()}
if(!$FrontendOnly) { Build 'BASIC' @('src/apps/basic/basic.c','src/apps/basic/basic_prepare.c','src/apps/basic/basic_value.c','src/apps/basic/basic_guest.c','src/apps/basic/basic_store.c','src/apps/basic/basic_overlay.c','src/apps/app_overlay_cache.c') @('-DBASIC_ENGINE') $false }
$engineMap=Get-Content (Join-Path $work 'BASIC.map') -Raw
$engineEntry=Address $engineMap '_app_overlay_api'
$engineBytes=([IO.File]::ReadAllBytes((Join-Path $work 'BASIC.bin'))).Length
$engineBss=Address $engineMap $(if($Machine -eq '6502'){'__BSS_RUN__'}else{'__BSS_head'})
$engineBssBytes=if($Machine -eq '6502'){Address $engineMap '__BSS_SIZE__'}else{(Address $engineMap '__BSS_UNINITIALIZED_head')-$engineBss}
if(!$FrontendOnly) { Build 'BASICCTL' @($syscall,'src/apps/basic/basic_control.c','src/apps/basic/basic_report.c','src/apps/app_overlay_cache.c') @() $false }
$controlMap=Get-Content (Join-Path $work 'BASICCTL.map') -Raw
$controlBytes=([IO.File]::ReadAllBytes((Join-Path $work 'BASICCTL.bin'))).Length
$controlBss=Address $controlMap $(if($Machine -eq '6502'){'__BSS_RUN__'}else{'__BSS_head'})
$controlBssBytes=if($Machine -eq '6502'){Address $controlMap '__BSS_SIZE__'}else{(Address $controlMap '__BSS_UNINITIALIZED_head')-$controlBss}
$controlEntry=Address $controlMap '_app_overlay_api'
if(!$FrontendOnly) {
    Build 'BASICDEV' (@($syscall,'src/apps/app_overlay_cache.c','src/apps/basic/basic_device.c','src/apps/basic/basic_value.c','src/apps/basic/basic_store.c',
        'src/apps/app_input_state.c','src/apps/app_vera_gfx.c','src/apps/app_graphics_session.c',
        'src/apps/app_frame.c','src/apps/app_vera_audio.c','src/apps/app_bitmap.c','src/apps/app_platform_vera.c')+$io) @('-DBASIC_IO_MODULE') $false
}
$deviceMap=Get-Content (Join-Path $work 'BASICDEV.map') -Raw
$deviceBytes=([IO.File]::ReadAllBytes((Join-Path $work 'BASICDEV.bin'))).Length
$deviceBss=Address $deviceMap $(if($Machine -eq '6502'){'__BSS_RUN__'}else{'__BSS_head'})
$deviceBssBytes=if($Machine -eq '6502'){Address $deviceMap '__BSS_SIZE__'}else{(Address $deviceMap '__BSS_UNINITIALIZED_head')-$deviceBss}
$deviceEntry=Address $deviceMap '_app_overlay_api'
if($controlBytes -gt 4096 -or $deviceBytes -gt 24575) { throw 'BASIC module exceeds its private cache slot' }
if(!$FrontendOnly) { Build 'BASICIO' (@('src/apps/basic/basic_io.c','src/apps/basic/basic_string_store.c','src/apps/basic/basic_string_target.c','src/apps/basic/basic_string_mail.c','src/apps/basic/basic_value.c','src/apps/basic/basic_store.c','src/apps/basic/basic_io_overlay.c','src/apps/app_overlay_cache.c','src/apps/app_platform_led.c','src/drivers/driver_led_bank.c')+$io) @('-DBASIC_IO_MODULE') $false }
if(!$FrontendOnly) { Build 'BASICSTR' @('src/apps/app_capabilities.c','src/apps/basic/basic_prepare.c','src/apps/basic/basic_string.c','src/apps/basic/basic_string_store.c','src/apps/basic/basic_string_target.c','src/apps/basic/basic_string_mail.c','src/apps/basic/basic_string_execute.c','src/apps/basic/basic_value.c','src/apps/basic/basic_store.c','src/apps/basic/basic_io_overlay.c','src/apps/app_overlay_cache.c') @('-DBASIC_STRING_MODULE') $false }
if(!$FrontendOnly) { Build 'BASICMEM' @('src/apps/basic/basic_memory.c','src/apps/basic/basic_string_store.c','src/apps/basic/basic_string_target.c','src/apps/basic/basic_value.c','src/apps/basic/basic_store.c','src/apps/basic/basic_io_overlay.c','src/apps/app_overlay_cache.c') @('-DBASIC_MEMORY_MODULE') $false }
$cacheDefines=@()
foreach($pair in @(@('BASICIO','IO'),@('BASICSTR','STR'),@('BASICMEM','MEM'))) {
    $map=Get-Content (Join-Path $work ($pair[0]+'.map')) -Raw
    $bytes=([IO.File]::ReadAllBytes((Join-Path $work ($pair[0]+'.bin')))).Length
    if($bytes -gt 16384 -or $engineBytes -gt 16384) { throw 'BASIC spare-source cache slot exceeded' }
    $bss=Address $map $(if($Machine -eq '6502'){'__BSS_RUN__'}else{'__BSS_head'})
    $bssBytes=if($Machine -eq '6502'){Address $map '__BSS_SIZE__'}else{(Address $map '__BSS_UNINITIALIZED_head')-$bss}
    $prefix=$pair[1]; $sizeName=if($prefix -eq 'IO'){'IO_BYTES_IMAGE'}else{$prefix+'_BYTES'}
    $cacheDefines+="-DBASIC_$sizeName=$bytes","-DBASIC_$($prefix)_ENTRY=$(Address $map '_app_overlay_api')","-DBASIC_$($prefix)_BSS=$bss","-DBASIC_$($prefix)_BSS_BYTES=$bssBytes"
}
if($InputDiagnostics -and $Machine -ne 'z80') { throw 'Input diagnostics currently require Z80' }
$diagDefines=if($InputDiagnostics){@('-DBASIC_INPUT_DIAGNOSTICS')}else{@()}
$frontendInput=if($Machine -eq 'z80'){@('src/apps/basic/basic_mouse_queue.c')}else{@()}
Build 'stub' (@($startup,$syscall,'src/apps/basic/basic_app.c','src/apps/app_overlay.c')+$io+$frontendInput) (@("-DBASIC_ENGINE_BYTES=$engineBytes","-DBASIC_ENGINE_ENTRY=$engineEntry","-DBASIC_ENGINE_BSS=$engineBss","-DBASIC_ENGINE_BSS_BYTES=$engineBssBytes","-DBASIC_CONTROL_BYTES=$controlBytes","-DBASIC_CONTROL_BSS=$controlBss","-DBASIC_CONTROL_BSS_BYTES=$controlBssBytes","-DBASIC_CONTROL_ENTRY=$controlEntry","-DBASIC_DEVICE_BYTES=$deviceBytes","-DBASIC_DEVICE_BSS=$deviceBss","-DBASIC_DEVICE_BSS_BYTES=$deviceBssBytes","-DBASIC_DEVICE_ENTRY=$deviceEntry")+$cacheDefines+$diagDefines) $true
if($FrontendOnly) { return }
$rtc=if($Machine -eq '6502'){'src/platform/6502/app/rtc_timestamp_6502.s'}else{'src/platform/z80/app/rtc_timestamp_z80.asm'}
$read=if($Machine -eq '6502'){'src/platform/6502/common/vera_sd_read_6502.s'}else{'src/platform/z80/common/vera_sd_read_z80.asm'}
$write=if($Machine -eq '6502'){'src/platform/6502/common/vera_sd_write_6502.s'}else{'src/platform/z80/common/vera_sd_write_z80.asm'}
Build 'FWRITE' (@('src/apps/app_file_overlay.c','src/apps/app_fat_file_write.c','src/apps/app_platform_block.c',
    'src/drivers/driver_vera_sd.c','src/drivers/driver_vera_sd_write.c','src/drivers/block_device.c','src/drivers/block_device_write.c',
    'src/drivers/fat_read.c','src/drivers/fat_write_common.c','src/drivers/fat_timestamp.c','src/drivers/fat_file_write.c',$rtc,$read,$write)+$io) @('-DFAT_MUTATION_ONLY','-DFAT_FILE_STREAM') $false
