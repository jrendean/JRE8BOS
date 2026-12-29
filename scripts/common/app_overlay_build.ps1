function CheckExit([string]$step) { if($LASTEXITCODE -ne 0) { throw "App module build failed: $step" } }
function Address([string]$map,[string]$symbol) {
    if($Machine -eq '6502') { $pattern='(?m)(?:^|\s)'+[regex]::Escape($symbol)+'\s+([0-9A-F]{6})\s' }
    else { $pattern='(?m)^'+[regex]::Escape($symbol)+'\s*= \$([0-9A-F]+)' }
    $match=[regex]::Match($map,$pattern)
    if(!$match.Success) { throw "Missing map symbol: $symbol" }
    return [Convert]::ToInt32($match.Groups[1].Value,16)
}
function Build([string]$name,[string[]]$sources,[string[]]$defines,[bool]$fixedImage,[string]$frontend='BASIC') {
    if($name -like 'BASIC*' -or ($fixedImage -and $frontend -eq 'BASIC')) {
        $chunk=if($Machine -eq 'z80'){96}else{64}
        $defines+=@("-DBASIC_IO_BYTES=$chunk","-DAPP_OVERLAY_CACHE_BYTES=$chunk",'-DBASIC_CACHE_INPUT')
    }
    $auxiliary=$name -in @('BASICNUM','FPICK','PCMGAIN','RAYENG','RAYMENU','EDIALOG','EPROMPT')
    $binary=Join-Path $work "$name.bin"; $map=Join-Path $work "$name.map"
    if($Machine -eq '6502') {
        $config=Join-Path $work "$name.cfg"
        $layout=Get-Content (Join-Path $repoRoot 'src/platform/6502/app/transient.cfg') -Raw
        if(!$fixedImage) {
            $layout=$layout.Replace('start=$2D00, size=$5200',$(if($auxiliary){'start=$1000, size=$1600'}else{'start=$4200, size=$3B00'}))
            $layout=$layout.Replace('STARTUP:  load=RAM, type=ro;','STARTUP:  load=RAM, type=ro, optional=yes;')
            if($name -eq 'PCMGAIN'){$layout=$layout.Replace('  BSS:', '  PCMGAIN: load=RAM, type=ro, align=$100;'+[Environment]::NewLine+'  BSS:')}
            # The engine's initialized mutable bytes must be in its prefix.
            # Code/RODATA then form an immutable suffix eligible for reuse.
            if($name -eq 'BASIC') {
                $layout=$layout.Replace('  CODE:     load=RAM, type=ro;',"  DATA:     load=RAM, type=rw, define=yes;`r`n  CODE:     load=RAM, type=ro;")
                $layout=$layout.Replace('  DATA:     load=RAM, type=rw;','')
            }
        }
        if($name -eq 'RAYENG' -and $defines -contains '-DRC_PAGE_COLUMN') {
            $layout=$layout.Replace('  BSS:', '  RC_COLUMN: load=RAM, type=bss, align=$100, define=yes;'+[Environment]::NewLine+'  BSS:')
        }
        [IO.File]::WriteAllText($config,$layout,[Text.Encoding]::ASCII)
        $arguments=@('--cpu','65C02','-t','none','-Os','-D_6502','-DJRE8BOS_APP','-Isrc/include','-Isrc/apps/common')+$defines+$sources+@('-C',$config,'-m',$map,'-vm','-o',$binary)
        if(($fixedImage -and $frontend -eq 'BASIC') -or $name -in @('VI','EDIT','ELIB','FPICK','RAYENG','RAYMENU','EDIALOG','EPROMPT')) { $arguments=@('--static-locals')+$arguments }
        $compiler=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command cl65
        if((Invoke-Cc65Build -Compiler $compiler -CompilerArguments $arguments -BaseDirectory $repoRoot) -ne 0) {
            throw "App module build failed: $name"
        }
        $text=Get-Content -LiteralPath $map -Raw
        $bss=Address $text '__BSS_RUN__'; $bssSize=Address $text '__BSS_SIZE__'
        if($name -eq 'RAYENG' -and $defines -contains '-DRC_PAGE_COLUMN') {
            # Include both mutable segments and their gap in the loader's
            # single contiguous BSS range; the column must be cleared/owned.
            $columnBss=Address $text '__RC_COLUMN_RUN__'
            $bssSize+=$bss-$columnBss;$bss=$columnBss
        }
    } else {
        $memory=Join-Path $work "$name-memory.asm"
        $layout=(Get-Content (Join-Path $repoRoot 'src/platform/z80/app/transient_memory.asm') -Raw) -replace '(?im)^org 0x7800\r?\n',''
        $layout=$layout.Replace('section code_l_sdcc',"section code_l`r`nsection code_l_sdcc")
        if(!$fixedImage) { $layout=$layout.Replace('org 0x2D00',$(if($auxiliary){'org 0x1000'}else{'org 0x4200'})) }
        if($name -eq 'PCMGAIN'){$layout=$layout.Replace('section rodata_pcm_levels',"section rodata_pcm_levels`nalign 256")}
        [IO.File]::WriteAllText($memory,$layout,[Text.Encoding]::ASCII)
        $arguments=@('+z80','--no-crt','-SO3','--opt-code-size','-D_Z80','-DJRE8BOS_APP','-Isrc/include','-Isrc/apps/common',$memory)+$defines+$sources+@('-bn',$binary,'-m')
        & (Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command zcc) @arguments; CheckExit $name
        $text=Get-Content -LiteralPath $map -Raw
        $bss=Address $text '__BSS_head'; $bssSize=(Address $text '__BSS_UNINITIALIZED_head')-$bss
    }
    if($name -eq 'PCMGAIN' -and (Address $text '_levels') -ne 0x1100){throw 'PCM gain maps must start at $1100'}
    $bytes=[IO.File]::ReadAllBytes($binary)
    $base=if($fixedImage){0x2D00}elseif($auxiliary){0x1000}else{0x4200}; $limit=if($fixedImage){0x4000}elseif($auxiliary){0x2600}else{0x7D00}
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
        Copy-Item -LiteralPath $binary -Destination (Join-Path $out "$frontend.COM")
        Copy-Item -LiteralPath $map -Destination (Join-Path $out "$frontend.map")
    } else {
        $entry=Address $text '_app_overlay_api'
        if($entry -lt $base -or $entry -ge $base+$bytes.Length) { throw 'Overlay API outside image' }
        $kind=if($name -eq 'BASIC'){1}elseif($name -eq 'BASICIO'){3}elseif($name -eq 'BASICSTR'){4}elseif($name -eq 'BASICMEM'){5}elseif($name -eq 'BASICCTL'){6}elseif($name -eq 'BASICDEV'){7}elseif($name -eq 'VI'){8}elseif($name -eq 'BASICFIL'){9}elseif($name -eq 'BASICEXT'){19}elseif($name -eq 'BASICRTC'){20}elseif($name -eq 'BASICNUM'){21}elseif($name -eq 'GAMECFG'){10}elseif($name -eq 'EDIT'){11}elseif($name -eq 'ELIB'){12}elseif($name -eq 'EDIALOG'){17}elseif($name -eq 'EPROMPT'){18}elseif($name -eq 'PCMGAIN'){14}elseif($name -eq 'RAYENG'){15}elseif($name -eq 'RAYMENU'){16}elseif($auxiliary){13}else{2}; $cpu=if($Machine -eq '6502'){1}else{2}
        $version=if($name -like 'BASIC*'){26}elseif($name -in @('VI','EDIT','ELIB','EDIALOG','EPROMPT')){16}else{12}
        $header=[byte[]](74,56,79,86,$version,$cpu,$kind,0,0,0,0,0,0,0,0,0,0,0,0,0)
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

# One source/flag recipe for the file writer shared by BASIC, VI and GAMECFG.
function Build-SharedFileWriter {
    $rtc=if($Machine -eq '6502'){'src/platform/6502/app/rtc_timestamp_6502.s'}else{'src/platform/z80/app/rtc_timestamp_z80.asm'}
    $read=if($Machine -eq '6502'){'src/platform/6502/common/vera_sd_read_6502.s'}else{'src/platform/z80/common/vera_sd_read_z80.asm'}
    $write=if($Machine -eq '6502'){'src/platform/6502/common/vera_sd_write_6502.s'}else{'src/platform/z80/common/vera_sd_write_z80.asm'}
    $writerIo=if($Machine -eq 'z80'){@('src/platform/z80/common/io_z80.asm')}else{@()}
    Build 'FWRITE' (@('src/apps/common/app_file_overlay.c','src/apps/common/app_fat_prepare.c','src/apps/common/app_fat_file_write.c','src/apps/common/app_platform_block.c',
        'src/drivers/driver_vera_sd.c','src/drivers/driver_vera_sd_write.c','src/drivers/block_device.c','src/drivers/block_device_write.c',
        'src/drivers/fat_read.c','src/drivers/fat_write_common.c','src/drivers/fat_timestamp.c','src/drivers/fat_file_entry.c','src/drivers/fat_file_write.c',
        $rtc,$read,$write)+$writerIo) @('-DFAT_MUTATION_ONLY','-DFAT_FILE_STREAM') $false
}
