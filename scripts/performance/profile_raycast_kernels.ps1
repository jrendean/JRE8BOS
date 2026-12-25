param([string]$ToolRoot='')
# Rebuild one C fallback at a time around the selected combined configuration.
# No physical-device writes. Restore/stage the production build even on failure.
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$root=Join-Path $repo 'output/tests/raycast-kernels'
New-Item -ItemType Directory -Force $root | Out-Null
Push-Location $repo
function MakeGame([string[]]$options) {
    $previous=$ErrorActionPreference
    try {
        $ErrorActionPreference='Continue'
        & make -o system_6502 -o system_z80 app_6502_RAYCAST app_z80_RAYCAST @options *> "$root/build.log"
        $result=$LASTEXITCODE
    } finally {$ErrorActionPreference=$previous}
    if($result){throw 'RAYCAST profile build failed; see build.log'}
}
function Invoke-Measurement([string]$case,[string[]]$cpus=@('6502','z80')) {
    & "$PSScriptRoot/../build/stage_raycast.ps1" *> "$root/stage.log"
    foreach($cpu in $cpus) {
        $destination=Join-Path $root "$case/$cpu"
        New-Item -ItemType Directory -Force "$destination/raycast-build" | Out-Null
        foreach($file in @('RAYCAST.COM','RAYCAST.map','RAYENG.OVL','RAYMENU.OVL')) {Copy-Item "output/$cpu/$file" $destination}
        Copy-Item "output/$cpu/raycast-build/RAYENG.map" "$destination/raycast-build"
        Copy-Item "output/emulator/images/$cpu/sdcard.img" $destination
        & $script:exe $cpu "output/rom/$cpu/rom_burn.bin" "$destination/sdcard.img" "$destination/RAYCAST.map" "$destination/frame" *> "output/logs/raycast-kernels-$case-$cpu.log"
        if($LASTEXITCODE){throw "RAYCAST $case $cpu profile failed"}
    }
}
try {
    $script:exe=Build-HostGuestHarness -Source 'tests/games/raycast/guest.c' -Destination "$root/guest.exe"
    $env:JRE8BOS_RAYCAST_COST=1
    MakeGame @();Invoke-Measurement 'combined'
    MakeGame @('RAYCAST_FOREGROUND=c');Invoke-Measurement 'c-foreground'
    MakeGame @()
    foreach($cpu in @('6502','z80')) {& "$PSScriptRoot/../build/build_raycast_engine.ps1" -Machine $cpu -CProjection *> "$root/engine-$cpu.log"}
    Invoke-Measurement 'c-projection'
    MakeGame @('RAYCAST_Z80_CAST=c');Invoke-Measurement 'c-cast' @('z80')
} finally {
    Remove-Item Env:JRE8BOS_RAYCAST_COST -ErrorAction SilentlyContinue
    try {MakeGame @();& "$PSScriptRoot/../build/stage_raycast.ps1" *> "$root/stage-final.log"} finally {Pop-Location}
}
