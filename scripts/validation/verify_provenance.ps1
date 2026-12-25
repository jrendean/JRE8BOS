$ErrorActionPreference = 'Stop'
$repo = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent

# Offline identity checks, not a license verdict or an upstream conformance test.
# Reuse the explicit-byte asset oracle rather than validating zero-filled arrays.
& (Join-Path $PSScriptRoot '../test/test_vera_assets.ps1')
$manifest = Import-Csv (Join-Path $repo 'docs/completed/audit/PROVENANCE_FILES.csv')
foreach ($record in $manifest) {
    $path = Join-Path $repo $record.Path
    if ((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $record.SHA256) {
        throw "Provenance identity changed: $($record.Path); review source and notices"
    }
    Write-Output "PASS: $($record.Path)"
}

# Keep the newly established palette source's exact upstream notice.
$paletteNotice=Join-Path $repo 'assets/vera/LICENSE.vera'
if((Get-FileHash -LiteralPath $paletteNotice -Algorithm SHA256).Hash -ne '85EB364D52C3EEF12F4AE0BD61970DBD415F411F1BC3ACB4ACC63C77638BE15E') {
    throw 'Pinned VERA palette notice changed; review its source and terms'
}
Write-Output 'PASS: retained MIT VERA palette notice (512-byte payload checked above)'

# Current sourced fonts and retained notices; original investigation remains historical.
& (Join-Path $PSScriptRoot '../build/generate_fonts.ps1') -VerifyOnly
foreach($record in (Import-Csv (Join-Path $repo 'docs/audit/PROVENANCE_CLOSURE_FILES_20261224.csv'))) {
    if((Get-FileHash -LiteralPath (Join-Path $repo $record.Path)).Hash -ne $record.SHA256) {
        throw "Current provenance identity changed: $($record.Path)"
    }
}
Write-Output 'PASS: current sourced fonts and retained upstream terms'