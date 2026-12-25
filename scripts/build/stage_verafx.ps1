param([string]$OutputRoot='output')
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../common/app_staging.ps1')
$root=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputRoot)
if(!('Jre8Bos.VeraFlash.Wire' -as [type])) { Add-Type -Path (Join-Path $PSScriptRoot '../utils/vera_flash_transport.cs') }
$records=@()
foreach($board in @('6502','z80')) {
    $source=Join-Path $root "$board/VERAFX.COM"
    $target=Join-Path $root "sd/$board/DIAG/VERAFX.COM"
    $bytes=[IO.File]::ReadAllBytes($source)
    if(!$bytes.Length -or $bytes.Length -gt 0x4b00) { throw "Invalid VERAFX size: $source" }
    $target=Install-ManagedApp -Source $source -CardRoot (Join-Path $root "sd/$board") -Folder DIAG
    $hash=(Get-FileHash -LiteralPath $source).Hash
    if((Get-FileHash -LiteralPath $target).Hash -ne $hash) { throw 'Staged VERAFX differs.' }
    $crc='{0:X8}' -f [Jre8Bos.VeraFlash.Wire]::Crc($bytes,$bytes.Length)
    $records+=,[ordered]@{machine=$board;file=$target;bytes=$bytes.Length;crc32=$crc;sha256=$hash}
    Write-Output "$board $($bytes.Length) bytes CRC32 $crc -> $target"
}
$logs=Join-Path $root 'logs/verafx'
New-Item -ItemType Directory -Force $logs | Out-Null
$records | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $logs 'staging.json') -Encoding UTF8
& (Join-Path $PSScriptRoot 'update_emulator_sd.ps1') -Machine all -OutputRoot $root
