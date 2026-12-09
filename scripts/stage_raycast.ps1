param([ValidateSet('6502','z80','all')][string]$Machine='all',[string]$OutputRoot='output')
$ErrorActionPreference='Stop'
$repo=Split-Path $PSScriptRoot -Parent
if(![IO.Path]::IsPathRooted($OutputRoot)) {$OutputRoot=Join-Path $repo $OutputRoot}
$boards=if($Machine -eq 'all'){@('6502','z80')}else{@($Machine)}
foreach($cpu in $boards) {
    $destination=Join-Path $OutputRoot "sd/$cpu/GAMES"
    if(!(Test-Path (Join-Path $OutputRoot "sd/$cpu/SYSTEM.BIN"))) {throw "Stage the base $cpu system first: make $cpu"}
    New-Item -ItemType Directory -Force $destination | Out-Null
    Copy-Item -LiteralPath (Join-Path $OutputRoot "$cpu/RAYCAST.COM"),(Join-Path $OutputRoot "$cpu/RAYENG.OVL"),(Join-Path $OutputRoot "$cpu/RAYMENU.OVL") -Destination $destination
    & (Join-Path $PSScriptRoot 'update_emulator_sd.ps1') -Machine $cpu -OutputRoot $OutputRoot
}
