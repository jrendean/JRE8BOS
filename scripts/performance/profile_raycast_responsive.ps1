param([ValidateSet('6502','z80')][string[]]$Machine=@('6502','z80'))
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$root=Join-Path $repo 'output/tests/raycast-responsive'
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
    if($result){throw 'RAYCAST build failed; see output/tests/raycast-responsive/build.log'}
}
function Invoke-Case([string]$case,[switch]$Existing,[switch]$Half) {
    if(!$Existing){& "$PSScriptRoot/../build/stage_raycast.ps1" *> "$root/stage.log"}
    if($Half){$env:JRE8BOS_RAYCAST_RESPONSIVE=1}
    try {
        foreach($cpu in $Machine) {
            $d=Join-Path $root "$case/$cpu"
            $source=if($Half){Join-Path $root "combined/$cpu"}else{$d}
            New-Item -ItemType Directory -Force "$d/raycast-build" | Out-Null
            if(!$Existing -and !$Half) {
                foreach($file in @('RAYCAST.COM','RAYCAST.map','RAYENG.OVL','RAYMENU.OVL')) {Copy-Item "output/$cpu/$file" $d}
                Copy-Item "output/$cpu/raycast-build/RAYENG.map" "$d/raycast-build"
                Copy-Item "output/emulator/images/$cpu/sdcard.img" $d
            }
            $previous=$ErrorActionPreference
            try {
                $ErrorActionPreference='Continue'
                & $script:exe $cpu "output/rom/$cpu/rom_burn.bin" "$source/sdcard.img" "$source/RAYCAST.map" "$d/frame" *> "output/logs/raycast-responsive-$case-$cpu.log"
                $result=$LASTEXITCODE
            } finally {$ErrorActionPreference=$previous}
            if($result){throw "RAYCAST $case $cpu profile failed"}
        }
    } finally {if($Half){Remove-Item Env:JRE8BOS_RAYCAST_RESPONSIVE}}
}
try {
    $script:exe=Build-HostGuestHarness -Source tests/games/raycast/guest.c -Destination "$root/guest.exe"
    $env:JRE8BOS_RAYCAST_COST=1
    Invoke-Case 'baseline' -Existing
    Build-Game @();Invoke-Case 'combined'
    Invoke-Case '40R' -Existing -Half
    Build-Game @('RAYCAST_6502_RAY=c','RAYCAST_Z80_RAY=c');Invoke-Case 'c-setup'
} finally {
    Remove-Item Env:JRE8BOS_RAYCAST_COST -ErrorAction SilentlyContinue
    try {Build-Game @();& "$PSScriptRoot/../build/stage_raycast.ps1" *> "$root/stage-final.log"} finally {Pop-Location}
}
