[CmdletBinding()]
param(
    [ValidateSet('6502','z80','all')][string]$Machine='all',
    [string]$OutDir='output',
    [switch]$SkipImageUpdate
)
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$root=if([IO.Path]::IsPathRooted($OutDir)){$OutDir}else{Join-Path $repo $OutDir}
$boards=if($Machine -eq 'all'){@('6502','z80')}else{@($Machine)}
foreach($board in $boards) {
    $source=Join-Path $root $board;$sd=Join-Path $root "sd/$board"
    $files=@(@('GAMECFG.COM','UTILS'),@('GAMECFG.OVL','OS'),@('BRICKRUN.COM','GAMES'),@('SFXDEMO.COM','GAMES'))
    # Validate the paired package before modifying staging. Keep user CFG/MOD
    # files intact; remove only obsolete copies of this known utility.
    foreach($entry in $files) {if(!(Test-Path -LiteralPath (Join-Path $source $entry[0]))){throw "Missing settings artifact: $($entry[0])"}}
    $schemas=Join-Path $root 'generated/settings'
    foreach($name in @('J8GAME.GSC','BRICKRUN.GSC','SFXDEMO.GSC')) {
        if(!(Test-Path -LiteralPath (Join-Path $schemas $name))){throw "Missing settings schema: $name"}
    }
    foreach($entry in $files) {
        $destination=Join-Path $sd $entry[1]
        New-Item -ItemType Directory -Force -Path $destination | Out-Null
        Copy-Item -LiteralPath (Join-Path $source $entry[0]) -Destination $destination
    }
    Copy-Item -Path (Join-Path $schemas '*.GSC') -Destination (Join-Path $sd 'GAMES')
    # Shell lookup is current directory, OS, then UTILS. A copy-only SD upgrade
    # must also remove these aliases on the physical card (see the guide).
    foreach($legacy in @('GAMECFG.COM','OS/GAMECFG.COM')) {
        $path=Join-Path $sd $legacy
        if(Test-Path -LiteralPath $path -PathType Leaf){Remove-Item -LiteralPath $path}
    }
    Write-Output "Staged settings package: $sd (GAMECFG only in UTILS)"
}
if(!$SkipImageUpdate) { & (Join-Path $PSScriptRoot 'update_emulator_sd.ps1') -Machine $Machine -OutputRoot $root }
