param([string]$Executable)
$ErrorActionPreference='Stop'
$repoRoot=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
if(!$Executable) { $Executable=Join-Path $repoRoot 'output/tests/basic/basic-guest.exe' }
$runRoot=Join-Path $repoRoot ('output/tests/basic/smoke/'+[guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force -Path $runRoot | Out-Null
foreach($board in @('6502','z80')) {
    $staged=Join-Path $runRoot $board
    New-Item -ItemType Directory -Path $staged | Out-Null
    Copy-Item -Path (Join-Path $repoRoot "output/sd/$board/*") -Destination $staged -Recurse
    Copy-Item -LiteralPath (Join-Path $repoRoot "output/$board/BASIC.COM") -Destination (Join-Path $staged 'OS/BASIC.COM')
    Copy-Item -LiteralPath (Join-Path $repoRoot 'assets/basic/COUNT.BAS') -Destination $staged
    [IO.File]::WriteAllText((Join-Path $staged 'BAD.BAS'),"20 END`n10 PRINT 9`n",[Text.Encoding]::ASCII)
    $image=Join-Path $runRoot "$board.img"
    & (Join-Path $repoRoot 'scripts/create_sd_image.ps1') -Source $staged -Destination $image | Out-Null
    $before=(Get-FileHash -LiteralPath $image).Hash
    & $Executable $board (Join-Path $repoRoot "output/rom/$board/rom_burn.bin") $image
    if($LASTEXITCODE -ne 0) { throw "BASIC guest smoke failed: $board; $runRoot" }
    if((Get-FileHash -LiteralPath $image).Hash -ne $before) { throw 'Base image was modified' }
}
Write-Output "BASIC acceptance artifacts: $runRoot"
