[CmdletBinding()]
param(
    [ValidateSet('6502','z80','all')][string]$Machine='all',
    [string]$OutputRoot
)
$ErrorActionPreference='Stop'
if(!$OutputRoot) { $OutputRoot=Join-Path (Split-Path (Split-Path $PSScriptRoot -Parent) -Parent) 'output' }
$OutputRoot=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputRoot)
$boards=if($Machine -eq 'all'){@('6502','z80')}else{@($Machine)}
function SourceSignature([string]$source) {
    $records=@(Get-ChildItem -LiteralPath $source -Recurse -Force | Sort-Object FullName | ForEach-Object {
        $relative=$_.FullName.Substring($source.Length).Replace('\','/')
        if($_.PSIsContainer) { "D $relative" }
        else { "F $relative $((Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash)" }
    })
    $hash=[Security.Cryptography.SHA256]::Create()
    try { return [BitConverter]::ToString($hash.ComputeHash([Text.Encoding]::UTF8.GetBytes(($records -join "`n")))).Replace('-','') }
    finally { $hash.Dispose() }
}
foreach($board in $boards) {
    $source=Join-Path $OutputRoot "sd/$board"
    if(!(Test-Path -LiteralPath $source -PathType Container)) {
        if($Machine -eq 'all') { continue }
        throw "Staged SD folder is missing: $source"
    }
    foreach($stage in @('STAGE0.BIN','SYSTEM.BIN')) {
        if(!(Test-Path -LiteralPath (Join-Path $source $stage) -PathType Leaf)) { throw "Staged SD folder is incomplete: $source ($stage missing)" }
    }
    $destination=Join-Path $OutputRoot "emulator/images/$board/sdcard.img"
    $manifest="$destination.source.json"
    $signature=SourceSignature $source
    $previous=$null
    if(Test-Path -LiteralPath $manifest) {
        try { $previous=Get-Content -LiteralPath $manifest -Raw | ConvertFrom-Json } catch { $previous=$null }
    }
    if($previous -and $previous.Version -eq 1 -and $previous.Source -eq $source -and
       $previous.Signature -eq $signature -and (Test-Path -LiteralPath $destination -PathType Leaf) -and
       (Get-FileHash -LiteralPath $destination -Algorithm SHA256).Hash -eq $previous.ImageHash) {
        Write-Output "Emulator SD image is current: $destination"; continue
    }
    [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($destination)) | Out-Null
    $temporary="$destination.$([guid]::NewGuid().ToString('N')).tmp"
    $metadataTemporary="$temporary.json"
    try {
        & (Join-Path $PSScriptRoot 'create_sd_image.ps1') -Source $source -Destination $temporary | Out-Null
        if((SourceSignature $source) -ne $signature) { throw "Staged SD files changed during image generation: $source; retry after staging finishes." }
        $metadata=[ordered]@{Version=1;Source=$source;Signature=$signature;
            ImageHash=(Get-FileHash -LiteralPath $temporary -Algorithm SHA256).Hash}
        [IO.File]::WriteAllText($metadataTemporary,($metadata | ConvertTo-Json),[Text.Encoding]::UTF8)
        try {
            if(Test-Path -LiteralPath $destination) { [IO.File]::Replace($temporary,$destination,[NullString]::Value) }
            else { [IO.File]::Move($temporary,$destination) }
        } catch { throw "Cannot refresh emulator SD image '$destination'. If an emulator has it open, close that session and retry. Existing image preserved. $($_.Exception.Message)" }
        if(Test-Path -LiteralPath $manifest) { [IO.File]::Replace($metadataTemporary,$manifest,[NullString]::Value) }
        else { [IO.File]::Move($metadataTemporary,$manifest) }
        Write-Output "Updated emulator SD image: $destination"
    } finally {
        foreach($temporaryFile in @($temporary,$metadataTemporary)) {
            if(Test-Path -LiteralPath $temporaryFile) { Remove-Item -LiteralPath $temporaryFile -Force }
        }
    }
}
