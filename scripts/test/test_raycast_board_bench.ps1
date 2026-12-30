param([switch]$SkipBuild,[switch]$Tiles,[switch]$Scenes)
if($Scenes){$Tiles=$true}
$name=if($Tiles){"RAYBNCH2"}else{"RAYBENCH"}
$tag=if($Tiles){"raybench2"}else{"raycast-board"}
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
Push-Location $repo
try {
    if(!$SkipBuild) {
        $previous=$ErrorActionPreference
        try {$ErrorActionPreference='Continue';make -o system_6502 -o system_z80 "app_6502_$name" "app_z80_$name" *> "output/logs/$tag-build.log";$code=$LASTEXITCODE}
        finally {$ErrorActionPreference=$previous}
        if($code){throw 'Benchmark build failed'}
    }
    foreach($cpu in @('6502','z80')) {
        $map=Get-Content "output/$cpu/$name.map" -Raw
        if($cpu -eq '6502') {
            $m=[regex]::Match($map,'__RAM_LAST__\s+([0-9A-F]+)')
            if(!$m.Success -or [Convert]::ToInt32($m.Groups[1].Value,16) -gt 0x7D00){throw 'Benchmark exceeds 6502 stack reserve'}
        } else {
            $m=[regex]::Match($map,'__BSS_UNINITIALIZED_head\s*= \$([0-9A-F]+)')
            if(!$m.Success -or [Convert]::ToInt32($m.Groups[1].Value,16) -gt 0x7E00 -or (Get-Item "output/z80/$name.COM").Length -gt (0x7800-0x2D00)){throw 'Benchmark exceeds Z80 memory limits'}
        }
        if($Tiles) {
            Copy-Item "output/$cpu/RAYENG.OVL" "output/sd/$cpu/GAMES/RAYENG.OVL"
        }
        Copy-Item "output/$cpu/$name.COM" "output/sd/$cpu/GAMES/$name.COM"
    }
    if($Tiles) {
        & scripts/build/update_emulator_sd.ps1 -Machine all | Out-Null
    } else {
        & scripts/build/stage_raycast.ps1 *> output/logs/raycast-board-stage.log
    }
    $root="output/tests/$tag";New-Item -ItemType Directory -Force $root | Out-Null
    $exe=Build-HostGuestHarness -Source tests/games/raycast/guest.c -Destination "$root/guest.exe"
    $env:JRE8BOS_RAYCAST_BOARD_BENCH=1
    foreach($cpu in @('6502','z80')) {
        if($Scenes) {
            foreach($zone in 1..3) {
                & $exe $cpu "output/rom/$cpu/rom_burn.bin" "output/emulator/images/$cpu/sdcard.img" "output/$cpu/$name.map" "$root/zone$zone" $zone *> "output/logs/rc-scenes-$cpu-$zone.log"
                if($LASTEXITCODE){throw "$cpu zone $zone scene benchmark failed"}
            }
            continue
        }
        $previous=$ErrorActionPreference
        try {
            $ErrorActionPreference='Continue'
            & $exe $cpu "output/rom/$cpu/rom_burn.bin" "output/emulator/images/$cpu/sdcard.img" "output/$cpu/$name.map" "$root/frame" *> "output/logs/$tag-$cpu-emulator.log"
            $code=$LASTEXITCODE
        } finally { $ErrorActionPreference=$previous }
        if($code){throw "Benchmark $cpu guest failed; see output/logs/$tag-$cpu-emulator.log"}
        if($Tiles) {
            & scripts/performance/report_raybench2.ps1 -Machine $cpu
        }
        Write-Output "PASS $cpu board benchmark"
    }
    if($Scenes) { & scripts/performance/report_raycast_scenes.ps1 }
} finally {Remove-Item Env:JRE8BOS_RAYCAST_BOARD_BENCH -ErrorAction SilentlyContinue;Pop-Location}
