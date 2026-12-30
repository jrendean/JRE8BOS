param([switch]$SkipBuild,[switch]$Tiles,[switch]$Scenes,[switch]$Patterns)
if($Scenes -or $Patterns){$Tiles=$true}
$name=if($Tiles){"RAYBNCH2"}else{"RAYBENCH"}
$tag=if($Patterns){'raypatterns'}elseif($Tiles){"raybench2"}else{"raycast-board"}
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
Push-Location $repo
try {
    # The pattern experiment reuses the diagnostic filename. Isolate its
    # build, SD images and results from the normal board diagnostic.
    $build='output'
    $options=@("RAYBENCH_PATTERNS=off")
    if($Patterns){
        $build="output/tests/$tag/build"
        $options=@("OUTDIR=$build",'RAYBENCH_PATTERNS=on','-o','raycast_engine_6502','-o','raycast_engine_z80')
        foreach($cpu in '6502','z80'){
            New-Item -ItemType Directory -Force "$build/$cpu/raycast-build","$build/sd/$cpu" |Out-Null
            Copy-Item "output/sd/$cpu/*" "$build/sd/$cpu" -Recurse -Force
            Copy-Item "output/$cpu/raycast-build/RAYENG.map" "$build/$cpu/raycast-build"
            Copy-Item "output/$cpu/RAYENG.OVL" "$build/$cpu"
        }
    }
    $sceneTag=if($Patterns){"raypatterns"}else{"rc-scenes"}
    if(!$SkipBuild) {
        $previous=$ErrorActionPreference
        try {$ErrorActionPreference='Continue';make @options -o system_6502 -o system_z80 "app_6502_$name" "app_z80_$name" *> "output/logs/$tag-build.log";$code=$LASTEXITCODE}
        finally {$ErrorActionPreference=$previous}
        if($code){throw 'Benchmark build failed'}
    }
    foreach($cpu in @('6502','z80')) {
        $map=Get-Content "$build/$cpu/$name.map" -Raw
        if($cpu -eq '6502') {
            $m=[regex]::Match($map,'__RAM_LAST__\s+([0-9A-F]+)')
            if(!$m.Success -or [Convert]::ToInt32($m.Groups[1].Value,16) -gt 0x7D00){throw 'Benchmark exceeds 6502 stack reserve'}
        } else {
            $m=[regex]::Match($map,'__BSS_UNINITIALIZED_head\s*= \$([0-9A-F]+)')
            if(!$m.Success -or [Convert]::ToInt32($m.Groups[1].Value,16) -gt 0x7E00 -or (Get-Item "$build/z80/$name.COM").Length -gt (0x7800-0x2D00)){throw 'Benchmark exceeds Z80 memory limits'}
        }
        if($Tiles) {
            Copy-Item "$build/$cpu/RAYENG.OVL" "$build/sd/$cpu/GAMES/RAYENG.OVL"
        }
        Copy-Item "$build/$cpu/$name.COM" "$build/sd/$cpu/GAMES/$name.COM"
    }
    if($Tiles) {
        & scripts/build/update_emulator_sd.ps1 -Machine all -OutputRoot $build | Out-Null
    } else {
        & scripts/build/stage_raycast.ps1 *> output/logs/raycast-board-stage.log
    }
    $root="output/tests/$tag";New-Item -ItemType Directory -Force $root | Out-Null
    $exe=Build-HostGuestHarness -Source tests/games/raycast/guest.c -Destination "$root/guest.exe"
    $env:JRE8BOS_RAYCAST_BOARD_BENCH=1
    foreach($cpu in @('6502','z80')) {
        if($Scenes) {
            foreach($zone in 1..3) {
                & $exe $cpu "output/rom/$cpu/rom_burn.bin" "$build/emulator/images/$cpu/sdcard.img" "$build/$cpu/$name.map" "$root/zone$zone" $zone *> "output/logs/$sceneTag-$cpu-$zone.log"
                if($LASTEXITCODE){throw "$cpu zone $zone scene benchmark failed"}
            }
            continue
        }
        $previous=$ErrorActionPreference
        try {
            $ErrorActionPreference='Continue'
            & $exe $cpu "output/rom/$cpu/rom_burn.bin" "$build/emulator/images/$cpu/sdcard.img" "$build/$cpu/$name.map" "$root/frame" *> "output/logs/$tag-$cpu-emulator.log"
            $code=$LASTEXITCODE
        } finally { $ErrorActionPreference=$previous }
        if($code){throw "Benchmark $cpu guest failed; see output/logs/$tag-$cpu-emulator.log"}
        if($Tiles) {
            & scripts/performance/report_raybench2.ps1 -Machine $cpu -Patterns:$Patterns
        }
        Write-Output "PASS $cpu board benchmark"
    }
    if($Scenes) { & scripts/performance/report_raycast_scenes.ps1 -Patterns:$Patterns }
} finally {Remove-Item Env:JRE8BOS_RAYCAST_BOARD_BENCH -ErrorAction SilentlyContinue;Pop-Location}
