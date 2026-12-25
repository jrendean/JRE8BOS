[CmdletBinding()]
param(
    [ValidateSet('6502','z80','all')][string]$Machine='all',
    [string]$OutputRoot,
    [switch]$IncludeLocal
)
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
if(!$OutputRoot){$OutputRoot=Join-Path $repo 'output'}
$OutputRoot=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputRoot)
# Reuse the deterministic generator, but keep malformed/capacity fixtures out
# of the hardware folder. Supplied music remains explicitly opt-in and ignored.
$fixtures=Join-Path $OutputRoot 'tests/mod-staging/fixtures'
& (Join-Path $repo 'tests/mod/create_fixtures.ps1') -Destination $fixtures
$boards=if($Machine -eq 'all'){@('6502','z80')}else{@($Machine)}
foreach($board in $boards) {
    $destination=Join-Path $OutputRoot "sd/$board/MODS"
    New-Item -ItemType Directory -Force -Path $destination | Out-Null
    foreach($name in @('PROBE.MOD','PAN.MOD','STRESS.MOD')) {
        Copy-Item -LiteralPath (Join-Path $fixtures $name) -Destination $destination
    }
    if($IncludeLocal) {
        foreach($file in Get-ChildItem -LiteralPath (Join-Path $repo 'tests/fixtures/mod/local') -Filter '*.MOD' -File) {
            # Same alias as the native guest staging: the image builder excludes !.
            Copy-Item -LiteralPath $file.FullName -Destination (Join-Path $destination $file.Name.Replace('!',''))
        }
    }
    Write-Output "Staged MOD samples: $destination"
}
& (Join-Path $PSScriptRoot 'update_emulator_sd.ps1') -Machine $Machine -OutputRoot $OutputRoot
