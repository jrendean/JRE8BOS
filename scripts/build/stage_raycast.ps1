param([ValidateSet('6502','z80','all')][string]$Machine='all',[string]$OutputRoot='output',[string]$CandidateRoot='')
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
if(![IO.Path]::IsPathRooted($OutputRoot)) {$OutputRoot=Join-Path $repo $OutputRoot}
$boards=if($Machine -eq 'all'){@('6502','z80')}else{@($Machine)}
if($CandidateRoot) {
    if(![IO.Path]::IsPathRooted($CandidateRoot)) {$CandidateRoot=Join-Path $repo $CandidateRoot}
    # Validate the whole selection before promotion. Debug maps must follow
    # moved engine BSS/code, including the private map used by guest fixtures.
    foreach($cpu in $boards) {
        foreach($file in @('RAYCAST.COM','RAYCAST.map','RAYBENCH.COM','RAYBENCH.map','RAYENG.OVL','RAYMENU.OVL','raycast-build/RAYENG.map')) {
            if(!(Test-Path -LiteralPath (Join-Path $CandidateRoot "$cpu/$file") -PathType Leaf)) {throw "Incomplete $cpu candidate: $file"}
        }
    }
    foreach($cpu in $boards) {
        New-Item -ItemType Directory -Force (Join-Path $OutputRoot "$cpu/raycast-build") | Out-Null
        foreach($file in @('RAYCAST.COM','RAYCAST.map','RAYBENCH.COM','RAYBENCH.map','RAYENG.OVL','RAYMENU.OVL','raycast-build/RAYENG.map')) {
            Copy-Item -LiteralPath (Join-Path $CandidateRoot "$cpu/$file") -Destination (Join-Path $OutputRoot "$cpu/$file")
        }
    }
}
foreach($cpu in $boards) {
    $destination=Join-Path $OutputRoot "sd/$cpu/GAMES"
    if(!(Test-Path (Join-Path $OutputRoot "sd/$cpu/SYSTEM.BIN"))) {throw "Stage the base $cpu system first: make $cpu"}
    New-Item -ItemType Directory -Force $destination | Out-Null
    Copy-Item -LiteralPath (Join-Path $OutputRoot "$cpu/RAYCAST.COM"),(Join-Path $OutputRoot "$cpu/RAYENG.OVL"),(Join-Path $OutputRoot "$cpu/RAYMENU.OVL") -Destination $destination
    if($CandidateRoot) {Copy-Item -LiteralPath (Join-Path $OutputRoot "$cpu/RAYBENCH.COM") -Destination $destination}
    & (Join-Path $PSScriptRoot 'update_emulator_sd.ps1') -Machine $cpu -OutputRoot $OutputRoot
}
