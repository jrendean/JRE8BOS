[CmdletBinding()]
param([Parameter(Mandatory=$true)][string]$CardRoot)
$ErrorActionPreference='Stop'
$source=Join-Path $PSScriptRoot '../../assets/basic'
$target=Join-Path $CardRoot 'BASIC'

# Use the same layout for the SD trees and temporary guest images.
foreach($group in 'LEARN','DEMOS','TESTS') {
    $dest=Join-Path $target $group
    $files=Get-ChildItem -LiteralPath (Join-Path $source $group) -File |
        Where-Object { $_.Extension -in '.BAS','.TXT','.SPR' }
    if (!$files) { throw "No BASIC assets for $group" }
    New-Item -ItemType Directory -Force -Path $dest | Out-Null
    foreach($file in $files) {
        Copy-Item -LiteralPath $file.FullName -Destination $dest -Force
        # Retire identical copies from the former flat tree. Preserve local edits.
        $legacy=Join-Path $target $file.Name
        if(Test-Path -LiteralPath $legacy -PathType Leaf) {
            if((Get-FileHash -LiteralPath $legacy).Hash -eq (Get-FileHash -LiteralPath $file.FullName).Hash) {
                Remove-Item -LiteralPath $legacy
            } else {
                Write-Warning "Preserving different local file: $legacy"
            }
        }
    }
}
