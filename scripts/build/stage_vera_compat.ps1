param([string]$OutputRoot='output')
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../common/app_staging.ps1')
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$root=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputRoot)
if(!('Jre8Bos.VeraFlash.Wire' -as [type])) { Add-Type -Path (Join-Path $PSScriptRoot '../utils/vera_flash_transport.cs') }
$logs=Join-Path $root 'logs/vera-compat'
New-Item -ItemType Directory -Force $logs | Out-Null
$records=@()
foreach($board in @('6502','z80')) {
    $source=Join-Path $root "$board/VERACOMP.COM"
    $bytes=[IO.File]::ReadAllBytes($source)
    if(!$bytes.Length -or $bytes.Length -gt 0x4b00) { throw "Invalid observer size: $source" }
    $folder=Join-Path $root "sd/$board/DIAG"
    New-Item -ItemType Directory -Force $folder | Out-Null
    $target=Join-Path $folder 'VERACOMP.COM'
    $target=Install-ManagedApp -Source $source -CardRoot (Join-Path $root "sd/$board") -Folder DIAG
    $hash=(Get-FileHash -LiteralPath $source).Hash
    if((Get-FileHash -LiteralPath $target).Hash -ne $hash) { throw 'Staged observer differs.' }
    $crc='{0:X8}' -f [Jre8Bos.VeraFlash.Wire]::Crc($bytes,$bytes.Length)
    $records+=,[ordered]@{machine=$board;file=$target;bytes=$bytes.Length;crc32=$crc;sha256=$hash}
    Write-Output "$board $($bytes.Length) bytes CRC32 $crc -> $target"
}
$records | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $logs 'staging.json') -Encoding UTF8
$bundle=Join-Path $root 'tools/vera-compatibility'
foreach($relative in @('utils/capture_vera_compat.ps1','utils/vera_compat_report.ps1','common/raycast_serial.ps1','utils/vera_flash_transport.cs')) {
    $target=Join-Path $bundle "scripts/$relative"
    New-Item -ItemType Directory -Force (Split-Path $target -Parent) | Out-Null
    Copy-Item -LiteralPath (Join-Path (Split-Path $PSScriptRoot -Parent) $relative) -Destination $target -Force
    $legacy=Join-Path $bundle ('scripts/'+(Split-Path $relative -Leaf))
    if(Test-Path -LiteralPath $legacy -PathType Leaf){Remove-Item -LiteralPath $legacy}
}
foreach($board in @('6502','z80')) {
    New-Item -ItemType Directory -Force (Join-Path $bundle $board) | Out-Null
    Copy-Item -LiteralPath (Join-Path $root "$board/VERACOMP.COM") -Destination (Join-Path $bundle $board) -Force
    $reference=Join-Path $logs "$board-reference.json"
    if(Test-Path -LiteralPath $reference) { Copy-Item -LiteralPath $reference -Destination (Join-Path $bundle $board) -Force }
}
Copy-Item -LiteralPath (Join-Path $repo 'docs/hardware/VERA_COMPATIBILITY.md') -Destination (Join-Path $bundle 'README.md') -Force
Compress-Archive -Path (Join-Path $bundle '*') -DestinationPath (Join-Path $root 'tools/vera-compatibility.zip') -Force
& (Join-Path $PSScriptRoot 'update_emulator_sd.ps1') -Machine all -OutputRoot $root
