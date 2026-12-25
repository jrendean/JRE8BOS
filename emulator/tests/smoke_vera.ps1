[CmdletBinding()]
param([string]$Executable,[ValidateSet('6502','z80','all')][string]$Machine='all',[ValidateSet('rev4','r48.156.1','installed')][string]$VeraProfile='installed')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
if(!$Executable) { $Executable=Join-Path $repoRoot 'output/emulator/msvc/jre8emu_app_tests.exe' }
$Executable=(Resolve-Path -LiteralPath $Executable).Path
$runRoot=Join-Path $repoRoot ('output/emulator/vera-apps/'+[guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $runRoot -Force | Out-Null
$boards=if($Machine -eq 'all'){@('6502','z80')}else{@($Machine)}
foreach($board in $boards) {
    $image=Join-Path $runRoot "$board-sdcard.img"
    $staged=Join-Path $repoRoot "output/sd/$board"
    & (Join-Path $repoRoot 'scripts/build/create_sd_image.ps1') -Source $staged -Destination $image | Out-Null
    $before=(Get-FileHash -LiteralPath $image).Hash
    $rom=Join-Path $repoRoot "output/rom/$board/rom_burn.bin"
    & $Executable $board $rom $image $staged (Join-Path $runRoot $board) $VeraProfile
    if($LASTEXITCODE -ne 0) { throw "VERA apps failed for $board; artifacts: $runRoot" }
    if((Get-FileHash -LiteralPath $image).Hash -ne $before) { throw 'Guest changed the read-only base image.' }
    Get-FileHash -Algorithm SHA256 -LiteralPath $rom,(Join-Path $staged 'STAGE0.BIN'),(Join-Path $staged 'SYSTEM.BIN'),(Join-Path $staged 'UTILS/VERA.COM'),(Join-Path $staged 'GAMES/GAME.COM') |
        Select-Object Path,Hash | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $runRoot "$board-artifacts.json")
    Write-Output "PASS: $board at 10 MHz; unchanged base image"
}
if($Machine -eq 'all') {
    if((Get-FileHash -LiteralPath (Join-Path $runRoot '6502-game.bmp')).Hash -ne
       (Get-FileHash -LiteralPath (Join-Path $runRoot 'z80-game.bmp')).Hash) { throw 'Initial GAME frames differ between CPU profiles.' }
    Write-Output 'PASS: identical initial GAME frames on 6502 and Z80'
}
Write-Output "VERA app artifacts (serial, frames, sound, hashes): $runRoot"
