param([string]$BasicRoot='output',[ValidateSet('6502','z80')][string[]]$Machine=@('6502','z80'),
      [string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{''}))
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$work=Join-Path $repo 'output/tests/basic/compression'
New-Item -ItemType Directory -Force $work | Out-Null
$results=@()
foreach($board in $Machine) {
    $bytes=[IO.File]::ReadAllBytes((Join-Path $BasicRoot "$board/BASIC.OVL"))
    $bytes=[byte[]]$bytes[20..($bytes.Length-1)]
    $header="#define RAW_BYTES $($bytes.Length)u`nstatic const unsigned char raw[RAW_BYTES]={"+
            (($bytes | ForEach-Object { $_.ToString() }) -join ',')+"};`n"
    [IO.File]::WriteAllText((Join-Path $work 'cache_payload.h'),$header)
    if($board -eq '6502') {
        $compiler=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command cl65
        & $compiler -t sim65c02 -Os "-I$work" tests/basic/cache_rle.c -o "$work/rle-6502"
        if($LASTEXITCODE -ne 0){throw 'RLE sim65 compilation failed'}
        $log=& (Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command sim65) "$work/rle-6502"
        if($LASTEXITCODE -ne 0){throw 'RLE sim65 failed'}
        $match=[regex]::Match(($log -join "`n"),'RLE raw=(\d+) packed=(\d+) copy=(\d+) encode=(\d+) decode=(\d+)')
        if(!$match.Success){throw 'Missing RLE measurements'}
        $results+=[pscustomobject]@{CPU=$board;Raw=[int]$match.Groups[1].Value;Packed=[int]$match.Groups[2].Value;Copy=[long]$match.Groups[3].Value;Encode=[long]$match.Groups[4].Value;Decode=[long]$match.Groups[5].Value}
    } else {
        $startup=Join-Path $work 'start.asm'; $layout=Join-Path $work 'memory.asm'
        [IO.File]::WriteAllText($startup,(Get-Content 'src/platform/z80/sys/system_image_start.asm' -Raw).Replace('0x83FF','0xEFFF'))
        [IO.File]::WriteAllText($layout,((Get-Content 'src/platform/z80/app/transient_memory.asm' -Raw) -replace '(?im)^org 0x7800\r?\n',''))
        & (Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command zcc) +z80 --no-crt -SO3 --opt-code-size -D_Z80 "-I$work" $layout $startup tests/basic/cache_rle.c -bn "$work/rle-z80.bin" -m
        if($LASTEXITCODE -ne 0){throw 'RLE Z80 compilation failed'}
        $map=Get-Content "$work/rle-z80.map" -Raw
        function Symbol([string]$name) {
            $m=[regex]::Match($map,'(?m)^'+[regex]::Escape($name)+'\s*= \$([0-9A-F]+)')
            if(!$m.Success){throw "Missing symbol $name"}; [Convert]::ToInt32($m.Groups[1].Value,16)
        }
        if((Symbol '__BSS_UNINITIALIZED_head') -gt 0xEDFF){throw 'RLE fixture overlaps its test stack allowance'}
        $memory=New-Object byte[] 65536; $program=[IO.File]::ReadAllBytes("$work/rle-z80.bin")
        [Array]::Copy($program,0,$memory,0x2D00,$program.Length); [IO.File]::WriteAllBytes("$work/input.bin",$memory)
        $ticks=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command z88dk-ticks
        & $ticks -pc 2d00 -end (Symbol '_bench_stop').ToString('X') -counter 100000000 -output "$work/output.bin" "$work/input.bin" | Out-Null
        if($LASTEXITCODE -ne 0){throw 'RLE Z80 verification failed'}
        $memory=[IO.File]::ReadAllBytes("$work/output.bin")
        if([BitConverter]::ToUInt16($memory,(Symbol '_bench_failure')) -ne 0 -or $memory[(Symbol '_bench_finished')] -ne 1){throw 'RLE Z80 round trip failed'}
        $row=@{CPU=$board;Raw=$bytes.Length;Packed=[BitConverter]::ToUInt16($memory,(Symbol '_bench_size'))}
        foreach($phase in @('copy','encode','decode')) {
            $log=& $ticks -pc 2d00 -start (Symbol "_bench_$($phase)_begin").ToString('X') -end (Symbol "_bench_$($phase)_end").ToString('X') -counter 100000000 "$work/input.bin"
            if($LASTEXITCODE -ne 0){throw "RLE $phase measurement failed"}
            $m=[regex]::Match(($log -join "`n"),'(\d+)\s*$'); if(!$m.Success){throw "Missing ticks count: $log"}
            $row[(Get-Culture).TextInfo.ToTitleCase($phase)]=[long]$m.Groups[1].Value
        }
        $results+=[pscustomobject]$row
    }
}
$results | Select-Object CPU,Raw,Packed,Copy,Encode,Decode | Export-Csv "$work/results.csv" -NoTypeInformation
$results | Select-Object CPU,Raw,Packed,Copy,Encode,Decode | Format-Table -AutoSize
Write-Host 'Flat-RAM codec experiment only; SD, bank mapping and production decoder space are excluded.'
