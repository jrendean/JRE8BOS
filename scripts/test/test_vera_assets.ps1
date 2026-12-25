$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
# Validate explicit C initializer bytes, not array size: C silently zero-fills
# a short initializer. Hashes identify the verified upstream payloads.
foreach($asset in @(
    @{Path='src/drivers/driver_vera_text.c';Symbol='vera_palette_data';Length=512;Hash='8405B23C61D7A8CCC7D92E6595D1C43C9F772E35EC66296C8ABFC1139F5CF52C'},
    @{Path='src/drivers/font_cp437.c';Symbol='font_cp437_8x8';Length=2048;Hash='D571CD74915E17F7D8ABA802CE774811DB51E7E5B35F469AC060C4C6857B25AD'}
)) {
    $source=Get-Content -LiteralPath (Join-Path $repo $asset.Path) -Raw
    $initializer=[regex]::Match($source,'(?s)\b'+$asset.Symbol+'\s*\[\d+\]\s*=\s*\{(.*?)\}').Groups[1].Value
    $bytes=[byte[]]@([regex]::Matches($initializer,'0x([0-9A-Fa-f]{2})\b') | ForEach-Object {[Convert]::ToByte($_.Groups[1].Value,16)})
    if($bytes.Length -ne $asset.Length){throw "$($asset.Symbol): expected $($asset.Length) explicit bytes, got $($bytes.Length)"}
    $sha=[Security.Cryptography.SHA256]::Create()
    try {$hash=([BitConverter]::ToString($sha.ComputeHash($bytes))).Replace('-','')} finally {$sha.Dispose()}
    if($hash -ne $asset.Hash){throw "$($asset.Symbol): source payload changed; review attribution and intended appearance"}
    if($asset.Symbol -eq 'vera_palette_data') {
        $reference=Join-Path $repo 'assets/vera/default_palette.bin'
        if((Get-Item -LiteralPath $reference).Length -ne 512 -or (Get-FileHash -LiteralPath $reference).Hash -ne $asset.Hash){throw 'Palette reference differs from verified source'}
    }
    Write-Host "PASS: $($asset.Symbol), $($bytes.Length) bytes, verified source hash"
}
