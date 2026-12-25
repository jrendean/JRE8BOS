param([string]$ToolRoot='',[ValidateSet('6502','z80')][string[]]$Machine=@('6502','z80'))
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$root=Join-Path $repo 'output/tests/raycast-paired'
New-Item -ItemType Directory -Force $root | Out-Null
Push-Location $repo
function Build-Game([string[]]$options) {
    $previous=$ErrorActionPreference
    try {
        $ErrorActionPreference='Continue'
        $targets=@($Machine | ForEach-Object {"app_${_}_RAYCAST"})
        & make -o system_6502 -o system_z80 @targets @options *> "$root/build.log"
        $result=$LASTEXITCODE
    } finally {$ErrorActionPreference=$previous}
    if($result){throw 'RAYCAST build failed; see output/tests/raycast-paired/build.log'}
}
function Invoke-Case([string]$case,[string[]]$cpus=$Machine,[switch]$Existing) {
    if(!$Existing){& "$PSScriptRoot/../build/stage_raycast.ps1" *> "$root/stage.log"}
    foreach($cpu in $cpus) {
        $d=Join-Path $root "$case/$cpu"
        if(!$Existing) {
            New-Item -ItemType Directory -Force "$d/raycast-build" | Out-Null
            foreach($file in @('RAYCAST.COM','RAYCAST.map','RAYENG.OVL','RAYMENU.OVL')) {Copy-Item "output/$cpu/$file" $d}
            Copy-Item "output/$cpu/raycast-build/RAYENG.map" "$d/raycast-build"
            Copy-Item "output/emulator/images/$cpu/sdcard.img" $d
        }
        & $script:exe $cpu "output/rom/$cpu/rom_burn.bin" "$d/sdcard.img" "$d/RAYCAST.map" "$d/frame" *> "output/logs/raycast-paired-$case-$cpu.log"
        if($LASTEXITCODE){throw "RAYCAST $case $cpu profile failed"}
    }
}
try {
    $script:exe=Build-HostGuestHarness -Source tests/games/raycast/guest.c -Destination "$root/guest.exe"
    $env:JRE8BOS_RAYCAST_COST=1
    Invoke-Case 'baseline' -Existing
    Build-Game @();Invoke-Case 'combined'
    Build-Game @('RAYCAST_CACHE=off');Invoke-Case 'no-cache'
    Build-Game @('RAYCAST_COLUMNS=serial');Invoke-Case 'serial'
    if($Machine -contains '6502') {Build-Game @('RAYCAST_6502_CAST=c');Invoke-Case 'c-cast' @('6502')}
} finally {
    Remove-Item Env:JRE8BOS_RAYCAST_COST -ErrorAction SilentlyContinue
    try {Build-Game @();& "$PSScriptRoot/../build/stage_raycast.ps1" *> "$root/stage-final.log"} finally {Pop-Location}
}
