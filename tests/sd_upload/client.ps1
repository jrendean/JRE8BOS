$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
# Exercise the real companion after another tool cached the shared frame types.
Add-Type -Path (Join-Path $repo 'scripts/utils/vera_flash_transport.cs')
$rejected=$false
try {
    & (Join-Path $repo 'scripts/utils/sd_upload.ps1') -Port INVALID -InFile (Join-Path $repo 'LICENSE') -Destination A:/TYPE.BIN
} catch {
    if($_.FullyQualifiedErrorId -like 'TYPE_ALREADY_EXISTS,*' -or !('Jre8Bos.SdUpload.Client' -as [type])){throw}
    $rejected=$true
}
if(!$rejected){throw 'Invalid port unexpectedly opened'}
try {
    Add-Type -Path @((Join-Path $repo 'scripts/utils/vera_flash_transport.cs'),(Join-Path $repo 'scripts/utils/sd_upload_transport.cs'),(Join-Path $PSScriptRoot 'client_fixture.cs')) -ErrorAction Stop
} catch {
    if($_.FullyQualifiedErrorId -notlike 'TYPE_ALREADY_EXISTS,*' -or !('Jre8Bos.SdUpload.Tests.Receiver' -as [type])){throw}
}
if([Jre8Bos.VeraFlash.Wire]::Crc([Text.Encoding]::ASCII.GetBytes('123456789'),9) -ne 0xCBF43926L){throw 'CRC check value differs'}
foreach($length in @(0,1,255,256,257,511,512,513,65535)) {
    $data=New-Object byte[] $length
    for($i=0;$i -lt $length;++$i){$data[$i]=[byte](($i*37 -bxor ($i -shr 8) -bxor 165) -band 255)}
    foreach($fault in @(0,1,2)) {
        $receiver=[Jre8Bos.SdUpload.Tests.Receiver]::new($data,$fault)
        $client=[Jre8Bos.SdUpload.Client]::new($receiver,3,0)
        $crc=$client.Upload($data)
        if($crc -ne [Jre8Bos.VeraFlash.Wire]::Crc($data,$length) -or !$receiver.Committed -or !$receiver.Closed -or $receiver.Publications -ne 1){throw 'Upload/CRC/retry failed'}
    }
}
foreach($fault in @(3,4,5,7)) {
    $data=[Text.Encoding]::ASCII.GetBytes('test data')
    $receiver=[Jre8Bos.SdUpload.Tests.Receiver]::new($data,$fault)
    $client=[Jre8Bos.SdUpload.Client]::new($receiver,3,0)
    $failed=$false
    try{$client.Upload($data) | Out-Null}catch{$failed=$true}
    if(!$failed -or !$receiver.Closed -or ($fault -ne 7 -and $receiver.Committed)){throw "Failure safety case $fault"}
}
$receiver=[Jre8Bos.SdUpload.Tests.Receiver]::new((New-Object byte[] 513),8)
$client=[Jre8Bos.SdUpload.Client]::new($receiver,3,0)
$message=''
try{$client.Upload((New-Object byte[] 513)) | Out-Null}catch{$message=$_.Exception.Message}
if($message -notmatch 'SD read/write error.*256 of 513 bytes; CRC32 [0-9A-F]{8}' -or
   !$receiver.Closed -or $receiver.Committed){throw 'Mid-transfer disk failure lost its offset/CRC or was published'}
$receiver=[Jre8Bos.SdUpload.Tests.Receiver]::new([byte[]]@(),0)
$client=[Jre8Bos.SdUpload.Client]::new($receiver,3,0)
$failed=$false
try{$client.Upload((New-Object byte[] 65536)) | Out-Null}catch{$failed=$true}
if(!$failed -or $receiver.Frames){throw 'Oversized input was transmitted'}
$root=Join-Path $repo ('output/tests/sd-upload-host/'+[guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force $root | Out-Null
$small=Join-Path $root 'small.bin';$large=Join-Path $root 'large.bin'
[IO.File]::WriteAllBytes($small,[byte[]]@(0,1,2));[IO.File]::WriteAllBytes($large,(New-Object byte[] 65536))
$shell=Join-Path $PSHOME 'powershell.exe'
if(!(Test-Path $shell)){$shell=(Get-Command pwsh).Source}
foreach($destination in @('A:/OS/../BAD.COM','B:/BAD.COM',"A:/BAD`rDIR",'A:/SPACE NAME.BIN','A:/*.COM')) {
    $ErrorActionPreference='Continue'
    $output=& $shell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $repo 'scripts/utils/sd_upload.ps1') -Port 'INVALID' -InFile $small -Destination $destination 2>&1
    $result=$LASTEXITCODE; $ErrorActionPreference='Stop'
    if(!$result -or ($output -join "`n") -notmatch 'Destination must'){throw 'Invalid destination reached serial initialization'}
}
$ErrorActionPreference='Continue'
$output=& $shell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $repo 'scripts/utils/sd_upload.ps1') -Port INVALID -InFile $large -Destination A:/LARGE.BIN 2>&1
$result=$LASTEXITCODE; $ErrorActionPreference='Stop'
if(!$result -or ($output -join "`n") -notmatch 'up to 65535'){throw 'Oversized file reached serial initialization'}
foreach($skip in @($false,$true)) {
    $arguments=@('-NoProfile','-ExecutionPolicy','Bypass','-File',(Join-Path $repo 'scripts/utils/sd_upload.ps1'),'-Port','INVALID','-InFile',$small,'-Destination','A:/UTILS/CRC32.COM')
    if($skip){$arguments+='-NoReadback'}
    $ErrorActionPreference='Continue';$output=& $shell @arguments 2>&1;$result=$LASTEXITCODE;$ErrorActionPreference='Stop'
    if(!$result){throw 'Invalid port unexpectedly opened'}
    $guarded=($output -join "`n") -match 'requires -NoReadback'
    if($guarded -eq $skip){throw 'Verifier bootstrap guard did not reject before serial I/O or accept explicit -NoReadback'}
}
Write-Output 'PASS: PC upload client boundary sizes, CRC/retry, failure/cancel/commit safety and preflight guards'
& (Join-Path $PSScriptRoot 'readback.ps1')
