[CmdletBinding()]
param([Parameter(Mandatory=$true)][ValidateSet('6502','z80')][string]$Machine,
      [string]$OutputRoot='output',[string]$OsApps,[string]$UtilsApps,
      [string]$GameApps,[string]$DiagApps,[switch]$SkipImageUpdate)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../common/app_staging.ps1')
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$root=if([IO.Path]::IsPathRooted($OutputRoot)){[IO.Path]::GetFullPath($OutputRoot)}else{[IO.Path]::GetFullPath((Join-Path $repo $OutputRoot))}
$source=Join-Path $root $Machine;$card=Join-Path $root "sd/$Machine"
$groups=[ordered]@{OS=$OsApps;UTILS=$UtilsApps;GAMES=$GameApps;DIAG=$DiagApps}
$files=@();$seen=@{}
foreach($folder in $groups.Keys) {
    foreach($name in @($groups[$folder] -split '\s+' | Where-Object {$_})) {
        if($name -notmatch '^[A-Z0-9_]{1,8}\.COM$' -or $seen.ContainsKey($name)) { throw "Invalid or duplicate app layout entry: $name" }
        $seen[$name]=$true
        $files+=,[pscustomobject]@{source=(Join-Path $source $name);folder=$folder}
    }
}
if(!$files.Count) { throw 'Supply app groups through the make apps_6502/apps_z80 target.' }
# Preflight every artifact before replacing files or removing legacy aliases.
foreach($file in @((Join-Path $source 'stage0.bin'),(Join-Path $source 'system.bin'))+@($files | ForEach-Object source)) {
    if(!(Test-Path -LiteralPath $file -PathType Leaf)) { throw "Missing staged artifact: $file" }
}
New-Item -ItemType Directory -Force $card | Out-Null
Copy-Item -LiteralPath (Join-Path $source 'stage0.bin') -Destination (Join-Path $card 'STAGE0.BIN') -Force
Copy-Item -LiteralPath (Join-Path $source 'system.bin') -Destination (Join-Path $card 'SYSTEM.BIN') -Force
foreach($file in $files) { Install-ManagedApp -Source $file.source -CardRoot $card -Folder $file.folder | Out-Null }
Write-Output "Staged $($files.Count) apps in OS/UTILS/GAMES/DIAG: $card (unmanaged content preserved)"
if(!$SkipImageUpdate) { & (Join-Path $PSScriptRoot 'update_emulator_sd.ps1') -Machine $Machine -OutputRoot $root }
