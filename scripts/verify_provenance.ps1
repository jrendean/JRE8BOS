$ErrorActionPreference = 'Stop'
$repo = Split-Path $PSScriptRoot -Parent

# Offline identity checks, not a license verdict or an upstream conformance test.
# Reuse the explicit-byte asset oracle rather than validating zero-filled arrays.
& (Join-Path $PSScriptRoot 'test_vera_assets.ps1')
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

# The representative LCD table still has a separate unresolved origin.
$source = Get-Content -LiteralPath (Join-Path $repo 'emulator/src/devices/lcd.c') -Raw
$match = [regex]::Match($source, '(?s)ascii\[95\]\[5\]\s*=\s*\{(.*?)\};')
if (!$match.Success) { throw 'LCD glyph initializer not found; review its provenance record' }
$initializer = [regex]::Replace($match.Groups[1].Value, '(?s)/\*.*?\*/|//[^\r\n]*', '')
$bytes = [byte[]]@([regex]::Matches($initializer, '0x[0-9a-fA-F]+|\b[0-9]+\b') | ForEach-Object {
    if ($_.Value.StartsWith('0x')) { [Convert]::ToByte($_.Value.Substring(2), 16) }
    else { [byte]$_.Value }
})
if ($bytes.Length -ne 475) { throw "LCD glyph payload: expected 475 bytes, got $($bytes.Length)" }
$sha = [Security.Cryptography.SHA256]::Create()
try { $hash = ([BitConverter]::ToString($sha.ComputeHash($bytes))).Replace('-', '') }
finally { $sha.Dispose() }
if ($hash -ne '64958AFFCAC90004721ECBDAFD969A910691D425987CBA64F781E143D79D12D0') {
    throw 'LCD glyph payload changed; review source identity and intended appearance'
}
Write-Output 'PASS: LCD printable payload identity (origin/license remains unresolved)'
