param([switch]$SkipBuild)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
Push-Location $repo
try {
    if(!$SkipBuild) {
        $previous=$ErrorActionPreference
        try {$ErrorActionPreference='Continue';make -o system_6502 -o system_z80 app_6502_RAYBENCH app_z80_RAYBENCH *> output/logs/raycast-board-build.log;$code=$LASTEXITCODE}
        finally {$ErrorActionPreference=$previous}
        if($code){throw 'Benchmark build failed'}
    }
    foreach($cpu in @('6502','z80')) {
        $map=Get-Content "output/$cpu/RAYBENCH.map" -Raw
        if($cpu -eq '6502') {
            $m=[regex]::Match($map,'__RAM_LAST__\s+([0-9A-F]+)')
            if(!$m.Success -or [Convert]::ToInt32($m.Groups[1].Value,16) -gt 0x7D00){throw 'Benchmark exceeds 6502 stack reserve'}
        } else {
            $m=[regex]::Match($map,'__BSS_UNINITIALIZED_head\s*= \$([0-9A-F]+)')
            if(!$m.Success -or [Convert]::ToInt32($m.Groups[1].Value,16) -gt 0x7E00 -or (Get-Item output/z80/RAYBENCH.COM).Length -gt (0x7800-0x2D00)){throw 'Benchmark exceeds Z80 memory limits'}
        }
        Copy-Item "output/$cpu/RAYBENCH.COM" "output/sd/$cpu/GAMES/RAYBENCH.COM"
    }
    & scripts/build/stage_raycast.ps1 *> output/logs/raycast-board-stage.log
    $root='output/tests/raycast-board';New-Item -ItemType Directory -Force $root | Out-Null
    $exe=Build-HostGuestHarness -Source tests/games/raycast/guest.c -Destination "$root/guest.exe"
    $env:JRE8BOS_RAYCAST_BOARD_BENCH=1
    foreach($cpu in @('6502','z80')) {
        & $exe $cpu "output/rom/$cpu/rom_burn.bin" "output/emulator/images/$cpu/sdcard.img" "output/$cpu/RAYBENCH.map" "$root/frame" *> "output/logs/raycast-board-$cpu-emulator.log"
        if($LASTEXITCODE){throw "Benchmark $cpu guest failed"}
        Write-Output "PASS $cpu board benchmark"
    }
} finally {Remove-Item Env:JRE8BOS_RAYCAST_BOARD_BENCH -ErrorAction SilentlyContinue;Pop-Location}
