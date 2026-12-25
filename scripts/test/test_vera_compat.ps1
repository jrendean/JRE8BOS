param([string]$AppRoot='output',[string]$RomRoot='output/rom',[ValidateSet('rev4','r48.156.1','installed')][string]$VeraProfile='installed')
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
. (Join-Path $PSScriptRoot '../common/app_staging.ps1')
Push-Location $repo
try {
    $root=Join-Path $repo ('output/tests/vera-compat/'+[guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Force $root | Out-Null
    $exe=Build-HostGuestHarness -Source tests/veracomp/guest.c -Destination (Join-Path $root 'guest.exe')
    foreach($board in @('6502','z80')) {
        $run=Join-Path $root $board; $sd=Join-Path $run 'sd'
        New-Item -ItemType Directory -Force $sd | Out-Null
        Copy-Item "output/sd/$board/*" $sd -Recurse
        Install-ManagedApp -Source (Join-Path $AppRoot "$board/VERACOMP.COM") -CardRoot $sd -Folder DIAG | Out-Null
        $image=Join-Path $run 'sd.img'
        & ./scripts/build/create_sd_image.ps1 -Source $sd -Destination $image | Out-Null
        $before=(Get-FileHash -LiteralPath $image).Hash
        $rom=Join-Path $RomRoot "$board/rom_burn.bin"
        if(![IO.Path]::IsPathRooted($rom)) { $rom=Join-Path $repo $rom }
        & $exe $board $rom $image $run $VeraProfile
        if($LASTEXITCODE) { throw "$board VERACOMP guest test failed." }
        if((Get-FileHash -LiteralPath $image).Hash -ne $before) { throw 'Observer modified the base image.' }
    }
    & ./tests/veracomp/report.ps1 -FixtureRoot $root -VeraProfile $VeraProfile
    & ./tests/veracomp/capture.ps1 -FixtureRoot $root
    $references=Join-Path $repo "output/logs/vera-compat/$VeraProfile"
    New-Item -ItemType Directory -Force $references | Out-Null
    foreach($board in @('6502','z80')) {
        Copy-Item -LiteralPath (Join-Path $root "$board/reference.json") -Destination (Join-Path $references "$board-reference.json") -Force
    }
    Write-Output "VERA compatibility evidence: $root"
} finally { Pop-Location }
