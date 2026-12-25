$ErrorActionPreference='Stop'
$repoRoot=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$runRoot=Join-Path $repoRoot ('output/emulator/image-settings-test/'+[guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $runRoot -Force | Out-Null
$builder=Join-Path $repoRoot 'scripts/build/create_sd_image.ps1'
foreach($board in @('6502','z80')) {
    $staged=Join-Path $repoRoot "output/sd/$board"
    $stage=Join-Path $runRoot "$board selected stage zero.bin"
    $system=Join-Path $runRoot "$board selected resident system.bin"
    Copy-Item -LiteralPath (Join-Path $staged 'STAGE0.BIN') -Destination $stage
    Copy-Item -LiteralPath (Join-Path $staged 'SYSTEM.BIN') -Destination $system
    $baseline=Join-Path $runRoot "$board-base.img"
    $selected=Join-Path $runRoot "$board-selected.img"
    & $builder -Source $staged -Destination $baseline | Out-Null
    & $builder -Source $staged -Destination $selected -Stage0 $stage -System $system | Out-Null
    $hash=(Get-FileHash -LiteralPath $baseline).Hash
    if($hash -ne (Get-FileHash -LiteralPath $selected).Hash) { throw "Stage overrides changed guest file names/contents: $board" }
    $rejected=$false
    try { & $builder -Source $staged -Destination $selected -Stage0 $stage -System $system | Out-Null } catch { $rejected=$true }
    if(!$rejected -or $hash -ne (Get-FileHash -LiteralPath $selected).Hash) { throw 'Existing image was not preserved.' }
    $native=Join-Path $repoRoot 'output/emulator/msvc/jre8emu_settings_tests.exe'
    if($board -eq '6502' -and (Test-Path -LiteralPath $native)) {
        $nativeImage=Join-Path $runRoot 'native selected card.img'
        & $native --build-image $repoRoot $nativeImage $stage $system
        if($LASTEXITCODE -ne 0 -or $hash -ne (Get-FileHash -LiteralPath $nativeImage).Hash) { throw 'Native settings builder did not use the selected files.' }
    }
    Write-Output "PASS: $board arbitrary stage filenames, deterministic SD content, existing image preserved"
}
Write-Output "Image settings test artifacts: $runRoot"
