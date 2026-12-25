param([string]$AppRoot='output')
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
. (Join-Path $PSScriptRoot '../common/app_staging.ps1')
Push-Location $repo
try {
    $root=Join-Path $repo ('output/tests/verafx/'+[guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Force $root | Out-Null
    $exe=Build-HostGuestHarness -Source tests/verafx/guest.c -Destination (Join-Path $root 'guest.exe')
    foreach($board in @('6502','z80')) {
        $sd=Join-Path $root "$board/sd"
        New-Item -ItemType Directory -Force $sd | Out-Null
        Copy-Item "output/sd/$board/*" $sd -Recurse
        Install-ManagedApp -Source (Join-Path $AppRoot "$board/VERAFX.COM") -CardRoot $sd -Folder DIAG | Out-Null
        $image=Join-Path $root "$board/sd.img"
        & ./scripts/build/create_sd_image.ps1 -Source $sd -Destination $image | Out-Null
        $before=(Get-FileHash -LiteralPath $image).Hash
        & $exe $board (Join-Path $repo "output/rom/$board/rom_burn.bin") $image (Join-Path $root "$board/serial.txt")
        if($LASTEXITCODE) { throw "$board VERAFX guest failed: $root" }
        if((Get-FileHash -LiteralPath $image).Hash -ne $before) { throw 'VERAFX modified the base image.' }
    }
    & ./tests/verafx/capture.ps1 -FixtureRoot $root
    Write-Output "VERAFX evidence: $root"
} finally { Pop-Location }
