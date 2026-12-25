$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
. (Join-Path $repo 'scripts/common/app_staging.ps1')
function Check([bool]$Value,[string]$Message) { if(!$Value) { throw $Message } }
$root=Join-Path $repo ('output/tests/app-staging/'+[guid]::NewGuid().ToString('N'))
$source=Join-Path $root '6502';$card=Join-Path $root 'sd/6502'
New-Item -ItemType Directory -Force $source,(Join-Path $card 'UTILS'),(Join-Path $card 'CUSTOM') | Out-Null
foreach($name in @('stage0.bin','system.bin','HELP.COM','VERAFX.COM')) { [IO.File]::WriteAllText((Join-Path $source $name),'new '+$name) }
foreach($name in @('VERAFX.COM','UTILS/VERAFX.COM','CUSTOM/USER.CFG','KEEP.TXT')) { [IO.File]::WriteAllText((Join-Path $card $name),'keep '+$name) }
$keep=(Get-FileHash (Join-Path $card 'CUSTOM/USER.CFG')).Hash
& (Join-Path $repo 'scripts/build/stage_apps.ps1') -Machine 6502 -OutputRoot $root -OsApps HELP.COM -DiagApps VERAFX.COM -SkipImageUpdate
Check ((Get-FileHash (Join-Path $card 'DIAG/VERAFX.COM')).Hash -eq (Get-FileHash (Join-Path $source 'VERAFX.COM')).Hash) 'DIAG copy differs.'
Check ((Test-Path (Join-Path $card 'OS/HELP.COM')) -and !(Test-Path (Join-Path $card 'UTILS/VERAFX.COM')) -and !(Test-Path (Join-Path $card 'VERAFX.COM'))) 'Canonical install left a shadowing legacy alias.'
Check ((Get-FileHash (Join-Path $card 'CUSTOM/USER.CFG')).Hash -eq $keep -and (Test-Path (Join-Path $card 'KEEP.TXT'))) 'Staging removed user content.'
$before=(Get-FileHash (Join-Path $card 'STAGE0.BIN')).Hash
[IO.File]::WriteAllText((Join-Path $source 'stage0.bin'),'changed stage')
$caught=$false
try { & (Join-Path $repo 'scripts/build/stage_apps.ps1') -Machine 6502 -OutputRoot $root -OsApps MISSING.COM -SkipImageUpdate } catch { $caught=$true }
Check ($caught -and (Get-FileHash (Join-Path $card 'STAGE0.BIN')).Hash -eq $before) 'Missing-file preflight changed an existing package.'
$caught=$false
try { & (Join-Path $repo 'scripts/build/stage_apps.ps1') -Machine 6502 -OutputRoot $root -OsApps HELP.COM -DiagApps HELP.COM -SkipImageUpdate } catch { $caught=$true }
Check $caught 'Duplicate app ownership accepted.'
$caught=$false
try { Install-ManagedApp -Source (Join-Path $source 'VERAFX.COM') -CardRoot $card -Folder '../outside' | Out-Null } catch { $caught=$true }
Check $caught 'Invalid target folder accepted.'
Write-Output 'PASS: canonical DIAG install, legacy alias removal, user-file preservation, complete preflight, duplicate ownership and folder bounds'
