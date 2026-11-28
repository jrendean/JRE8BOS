[CmdletBinding()]
param([Parameter(Mandatory=$true)][ValidateSet('6502','z80')][string]$Machine,[string]$OutDir='output',[switch]$FrontendOnly,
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
        $kind=if($name -eq 'BASIC'){1}elseif($name -eq 'BASICIO'){3}elseif($name -eq 'BASICSTR'){4}elseif($name -eq 'BASICMEM'){5}else{2}; $cpu=if($Machine -eq '6502'){1}else{2}
        $header=[byte[]](74,56,79,86,10,$cpu,$kind,0,0,0,0,0,0,0,0,0,0,0,0,0)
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
if(!$FrontendOnly) { Build 'BASIC' @('src/apps/basic/basic.c','src/apps/basic/basic_prepare.c','src/apps/basic/basic_value.c','src/apps/basic/basic_guest.c','src/apps/basic/basic_store.c','src/apps/basic/basic_overlay.c') @('-DBASIC_ENGINE') $false }
$engineMap=Get-Content (Join-Path $work 'BASIC.map') -Raw
$engineBytes=([IO.File]::ReadAllBytes((Join-Path $work 'BASIC.bin'))).Length
$engineBss=Address $engineMap $(if($Machine -eq '6502'){'__BSS_RUN__'}else{'__BSS_head'})
$engineBssBytes=if($Machine -eq '6502'){Address $engineMap '__BSS_SIZE__'}else{(Address $engineMap '__BSS_UNINITIALIZED_head')-$engineBss}
Build 'stub' (@($startup,$syscall,'src/apps/basic/basic_app.c','src/apps/app_overlay.c')+$io) @("-DBASIC_ENGINE_BYTES=$engineBytes","-DBASIC_ENGINE_BSS=$engineBss","-DBASIC_ENGINE_BSS_BYTES=$engineBssBytes") $true
if($FrontendOnly) { return }
Build 'BASICIO' (@('src/apps/basic/basic_io.c','src/apps/basic/basic_string_store.c','src/apps/basic/basic_string_target.c','src/apps/basic/basic_string_mail.c','src/apps/basic/basic_value.c','src/apps/basic/basic_store.c','src/apps/basic/basic_io_overlay.c','src/apps/app_platform_led.c','src/drivers/driver_led_bank.c')+$io) @('-DBASIC_IO_MODULE') $false
Build 'BASICSTR' @('src/apps/basic/basic_prepare.c','src/apps/basic/basic_string.c','src/apps/basic/basic_string_store.c','src/apps/basic/basic_string_target.c','src/apps/basic/basic_string_mail.c','src/apps/basic/basic_string_execute.c','src/apps/basic/basic_value.c','src/apps/basic/basic_store.c','src/apps/basic/basic_io_overlay.c') @('-DBASIC_STRING_MODULE') $false
Build 'BASICMEM' @('src/apps/basic/basic_memory.c','src/apps/basic/basic_string_store.c','src/apps/basic/basic_string_target.c','src/apps/basic/basic_value.c','src/apps/basic/basic_store.c','src/apps/basic/basic_io_overlay.c') @('-DBASIC_MEMORY_MODULE') $false
$rtc=if($Machine -eq '6502'){'src/platform/6502/app/rtc_timestamp_6502.s'}else{'src/platform/z80/app/rtc_timestamp_z80.asm'}
$read=if($Machine -eq '6502'){'src/platform/6502/common/vera_sd_read_6502.s'}else{'src/platform/z80/common/vera_sd_read_z80.asm'}
$write=if($Machine -eq '6502'){'src/platform/6502/common/vera_sd_write_6502.s'}else{'src/platform/z80/common/vera_sd_write_z80.asm'}
Build 'FWRITE' (@('src/apps/app_file_overlay.c','src/apps/app_fat_file_write.c','src/apps/app_platform_block.c',
    'src/drivers/driver_vera_sd.c','src/drivers/driver_vera_sd_write.c','src/drivers/block_device.c','src/drivers/block_device_write.c',
    'src/drivers/fat_read.c','src/drivers/fat_write_common.c','src/drivers/fat_timestamp.c','src/drivers/fat_file_write.c',$rtc,$read,$write)+$io) @('-DFAT_MUTATION_ONLY','-DFAT_FILE_STREAM') $false
