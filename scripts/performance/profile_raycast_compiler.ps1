# Isolated per-unit speed experiment; leaves shipping output untouched.
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
Push-Location $repo
try {
    $root='output/tests/raycast-inventory';$candidate="$root/compiler-build"
    $zcc=Resolve-ToolchainTool -Tool z88dk -Command zcc
    & $zcc +z80 --no-crt -SO3 --opt-code-speed -D_Z80 -DJRE8BOS_APP -DRC_ENGINE_CLIENT -DRC_NATIVE_RAY_Z80 -DRC_FUSED_CAST -Isrc/include -Isrc/apps/common -c src/apps/games/raycast/ray_cached_z80.c -o "$root/ray-speed.o"
    if($LASTEXITCODE){throw 'Per-unit compile failed'}
    New-Item -ItemType Directory -Force "$candidate/z80" | Out-Null
    $previous=$ErrorActionPreference
    try {
        $ErrorActionPreference='Continue'
        & make -o system_z80 app_z80_RAYCAST "OUTDIR=$candidate" "RAYCAST_Z80_RAY_ADAPTER=$root/ray-speed.o" *> output/logs/raycast-inventory-compiler-build.log
        $code=$LASTEXITCODE
    } finally {$ErrorActionPreference=$previous}
    if($code){throw 'Per-unit link failed'}
    New-Item -ItemType Directory -Force "$candidate/sd/z80" | Out-Null
    Copy-Item output/sd/z80/* "$candidate/sd/z80" -Recurse -Force
    & scripts/build/stage_raycast.ps1 -Machine z80 -OutputRoot $candidate *> output/logs/raycast-inventory-compiler-stage.log
    $d="$root/compiler/z80";New-Item -ItemType Directory -Force "$d/raycast-build" | Out-Null
    foreach($file in @('RAYCAST.COM','RAYCAST.map','RAYENG.OVL','RAYMENU.OVL')){Copy-Item "$candidate/z80/$file" $d}
    Copy-Item "$candidate/z80/raycast-build/RAYENG.map" "$d/raycast-build"
    Copy-Item "$candidate/emulator/images/z80/sdcard.img" $d
    $env:JRE8BOS_RAYCAST_COST=1
    & "$root/guest.exe" z80 output/rom/z80/rom_burn.bin "$d/sdcard.img" "$d/RAYCAST.map" "$d/frame" *> output/logs/raycast-inventory-compiler-z80-timing.log
    if($LASTEXITCODE){throw 'Per-unit game probe failed'}
} finally {Remove-Item Env:JRE8BOS_RAYCAST_COST -ErrorAction SilentlyContinue;Pop-Location}
