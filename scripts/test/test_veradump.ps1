param([string]$AppRoot='output/experiments/veradump',[switch]$SkipBuild)
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
Push-Location $repo
try {
    if(!$SkipBuild) {
        $make=Resolve-ToolchainTool -Tool make -Command make
        & $make app_6502_VERADUMP app_z80_VERADUMP "OUTDIR=$AppRoot"
        if($LASTEXITCODE) { throw 'VERADUMP build failed.' }
    }
    $root=Join-Path $repo ('output/tests/veradump/'+[guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Path $root -Force | Out-Null
    $exe=Build-HostGuestHarness -Source tests/veradump/guest.c -Destination (Join-Path $root 'guest.exe')
    foreach($board in @('6502','z80')) {
        $run=Join-Path $root $board; $sd=Join-Path $run 'sd'
        New-Item -ItemType Directory -Path $sd -Force | Out-Null
        Copy-Item "output/sd/$board/*" $sd -Recurse
        Copy-Item "$AppRoot/$board/VERADUMP.COM" (Join-Path $sd 'UTILS')
        $image=Join-Path $run 'sd.img'
        & ./scripts/build/create_sd_image.ps1 -Source $sd -Destination $image | Out-Null
        $before=(Get-FileHash -LiteralPath $image).Hash
        Push-Location $run
        try {
            & $exe $board (Join-Path $repo "output/rom/$board/rom_burn.bin") $image $run
            if($LASTEXITCODE) { throw "$board VERADUMP guest tests failed." }
        } finally { Pop-Location }
        if((Get-FileHash -LiteralPath $image).Hash -ne $before) { throw 'Guest changed the base SD image.' }
    }
    & ./tests/veradump/receiver.ps1 -FixtureRoot $root
    & ./tests/veradump/startup.ps1 -TestRoot (Join-Path $root 'pc-startup')
    & ./tests/veradump/baud.ps1
    Write-Output "VERADUMP evidence: $root"
} finally { Pop-Location }
