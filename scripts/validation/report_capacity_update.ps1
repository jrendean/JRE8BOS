param(
    [Parameter(Mandatory=$true)][string]$BaselineCsv,
    [Parameter(Mandatory=$true)][string]$FinalCsv,
    [Parameter(Mandatory=$true)][string]$OutCsv,
    [string]$OutputRoot='output'
)
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
function Resolve-ReportPath($path){if([IO.Path]::IsPathRooted($path)){return $path};return Join-Path $repo $path}
$root=Resolve-ReportPath $OutputRoot
$baseline=Import-Csv -LiteralPath (Resolve-ReportPath $BaselineCsv)
$final=Import-Csv -LiteralPath (Resolve-ReportPath $FinalCsv)
if(!('Jre8Bos.VeraFlash.Wire' -as [type])) {Add-Type -Path (Join-Path $PSScriptRoot '../utils/vera_flash_transport.cs')}
$records=@(foreach($row in $final) {
    $old=@($baseline | Where-Object {$_.CPU -eq $row.CPU -and $_.Artifact -eq $row.Artifact})
    if($old.Count -ne 1){throw "Baseline identity is missing/ambiguous: $($row.CPU)/$($row.Artifact)"}
    if($old[0].SHA256 -eq $row.SHA256){continue}
    $relative=if($row.Artifact -eq 'ROM'){"rom/$($row.CPU)/rom_burn.bin"}else{"$($row.CPU)/$($row.Artifact)"}
    $source=Join-Path $root $relative
    if((Get-FileHash -LiteralPath $source).Hash -ne $row.SHA256){throw "Build changed after inventory: $source"}
    $bytes=[IO.File]::ReadAllBytes($source)
    $target=if($row.Artifact -eq 'ROM'){'ROM programmer'}elseif($row.Artifact -eq 'system.bin'){'SYSTEM.BIN'}else{"OS/$($row.Artifact)"}
    if($row.Artifact -ne 'ROM') {
        $staged=Join-Path $root "sd/$($row.CPU)/$target"
        if((Get-FileHash -LiteralPath $staged).Hash -ne $row.SHA256){throw "Staging differs: $staged"}
    }
    [pscustomobject]@{machine=$row.CPU;file=$target;bytes=$bytes.Length;crc32=('{0:X8}' -f [Jre8Bos.VeraFlash.Wire]::Crc($bytes,$bytes.Length));sha256=$row.SHA256;source=(Join-Path $OutputRoot $relative).Replace('\','/')}
})
$destination=Resolve-ReportPath $OutCsv
New-Item -ItemType Directory -Force (Split-Path $destination -Parent) | Out-Null
$records | Export-Csv -LiteralPath $destination -NoTypeInformation
Write-Output "Verified update inventory: $($records.Count) changed images; SD copies match their builds. No deployment files changed."
