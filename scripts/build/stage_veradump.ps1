param([string]$OutputRoot='output')
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../common/app_staging.ps1')
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$root=if([IO.Path]::IsPathRooted($OutputRoot)){$OutputRoot}else{Join-Path $repo $OutputRoot}
if(!('Jre8Bos.VeraFlash.Wire' -as [type])) { Add-Type -Path (Join-Path $PSScriptRoot '../utils/vera_flash_transport.cs') }
$records=@()
foreach($board in @('6502','z80')) {
    $source=Join-Path $root "$board/VERADUMP.COM"
    $bytes=[IO.File]::ReadAllBytes($source)
    if(!$bytes.Length -or $bytes.Length -gt 0x4b00) { throw "Invalid transient size: $source" }
    $folder=Join-Path $root "sd/$board/DIAG"
    New-Item -ItemType Directory -Path $folder -Force | Out-Null
    $target=Join-Path $folder 'VERADUMP.COM'
    $target=Install-ManagedApp -Source $source -CardRoot (Join-Path $root "sd/$board") -Folder DIAG
    $hash=(Get-FileHash -LiteralPath $source).Hash
    if((Get-FileHash -LiteralPath $target).Hash -ne $hash) { throw 'Staged binary differs.' }
    $crc='{0:X8}' -f [Jre8Bos.VeraFlash.Wire]::Crc($bytes,$bytes.Length)
    $records+=,[ordered]@{machine=$board;file=$target;bytes=$bytes.Length;crc32=$crc;sha256=$hash}
    Write-Output "$board $($bytes.Length) bytes CRC32 $crc -> $target"
}
$logs=Join-Path $root 'logs/veradump'
New-Item -ItemType Directory -Path $logs -Force | Out-Null
$records | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $logs 'staging.json') -Encoding UTF8
$bundle=Join-Path $root 'tools/vera-flash-backup'
foreach($relative in @('utils/vera_flash_backup.ps1','utils/vera_flash_transport.cs','common/raycast_serial.ps1')) {
    $target=Join-Path $bundle "scripts/$relative"
    New-Item -ItemType Directory -Path (Split-Path $target -Parent) -Force | Out-Null
    Copy-Item -LiteralPath (Join-Path $repo "scripts/$relative") -Destination $target -Force
    $legacy=Join-Path $bundle ('scripts/'+(Split-Path $relative -Leaf))
    if(Test-Path -LiteralPath $legacy -PathType Leaf){Remove-Item -LiteralPath $legacy}
}
foreach($board in @('6502','z80')) {
    New-Item -ItemType Directory -Path (Join-Path $bundle $board) -Force | Out-Null
    Copy-Item -LiteralPath (Join-Path $root "$board/VERADUMP.COM") -Destination (Join-Path $bundle $board) -Force
}
Copy-Item -LiteralPath (Join-Path $repo 'docs/hardware/VERA_FLASH_BACKUP.md') -Destination (Join-Path $bundle 'README.md') -Force
$archive=Join-Path $root 'tools/vera-flash-backup.zip'
Compress-Archive -Path (Join-Path $bundle '*') -DestinationPath $archive -Force
Write-Output "PC receiver and both apps: $archive"
