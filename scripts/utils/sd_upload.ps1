[CmdletBinding(DefaultParameterSetName='Upload')]
param(
    [Parameter(Mandatory=$true)][Alias('Port')][ValidateNotNullOrEmpty()][string]$PortName,
    [Parameter(Mandatory=$true,ParameterSetName='Upload')][string]$InFile,
    [Parameter(Mandatory=$true,ParameterSetName='Upload')][string]$Destination,
    [Parameter(ParameterSetName='Upload')][switch]$Replace,
    [Parameter(ParameterSetName='Upload')][switch]$NoReadback,
    [Parameter(Mandatory=$true,ParameterSetName='Cancel')][switch]$Cancel,
    [ValidateSet(38400)][int]$Baud=38400,
    [ValidateRange(1,20)][int]$MaxRetries=5
)
$ErrorActionPreference='Stop'
function Wait-SdUploadPrompt {
    param($Connection,[int]$TimeoutMilliseconds=60000)
    $text='';$clock=[Diagnostics.Stopwatch]::StartNew()
    do {
        $text+=$Connection.ReadExisting()
        if($text -match '(?m)^A:\\[^\r\n>]*>\s*$'){return $text}
        Start-Sleep -Milliseconds 25
    } while($clock.ElapsedMilliseconds -lt $TimeoutMilliseconds)
    throw 'Timed out waiting for the board shell prompt.'
}
function Confirm-SdUploadStoredFile {
    param($Connection,[string]$Destination,[uint32]$Checksum)
    try {
        # CLOSE has been sent. Let the app restore its UART and shell before
        # sending another command or dropping the host connection.
        Wait-SdUploadPrompt $Connection | Out-Null
        foreach($ch in ("CRC32 $Destination`r").ToCharArray()) {
            $Connection.Write([string]$ch);Start-Sleep -Milliseconds 12
        }
        $text=Wait-SdUploadPrompt $Connection
        $expected='{0:X8}' -f $Checksum
        $pattern='(?m)^([0-9A-F]{8})  '+[regex]::Escape($Destination)+'\r*$'
        if($text -notmatch $pattern){throw 'CRC32.COM did not return a stored-file checksum; check that it is installed in UTILS.'}
        $observed=$Matches[1]
        if($observed -ne $expected){throw "Stored CRC32 mismatch for ${Destination}: expected $expected, received $observed."}
    } catch {
        throw "The upload committed, but readback verification failed. $($_.Exception.Message) Verify the destination before retrying."
    }
}
# Validate locally before opening a serial port or sending a shell command.
if(!$Cancel) {
    $source=(Resolve-Path -LiteralPath $InFile).Path
    if(!(Test-Path -LiteralPath $source -PathType Leaf)){throw 'InFile must be a regular file'}
    if((Get-Item -LiteralPath $source).Length -gt 65535){throw 'SDRECV supports files up to 65535 bytes; nothing was sent'}
    $bytes=[IO.File]::ReadAllBytes($source)
    $Destination=$Destination.Replace('\','/')
    if($Destination -notmatch '^(?:[Aa]:)?/?[A-Za-z0-9_~-]{1,8}(?:\.[A-Za-z0-9_~-]{1,3})?(?:/[A-Za-z0-9_~-]{1,8}(?:\.[A-Za-z0-9_~-]{1,3})?)*$') {
        throw 'Destination must be a current-drive 8.3 file path (A: optional); no spaces, wildcards or traversal'
    }
    if($Destination.Length -gt 31){throw 'Destination path is too long'}
    if(!$NoReadback -and $Destination -match '(?i)(?:^|/)CRC32\.COM$') {
        throw 'Uploading CRC32.COM requires -NoReadback so the newly uploaded verifier is not executed. Verify it separately afterward.'
    }
}
if(!('Jre8Bos.SdUpload.Client' -as [type])) {
    try {
        Add-Type -Path @((Join-Path $PSScriptRoot 'vera_flash_transport.cs'),(Join-Path $PSScriptRoot 'sd_upload_transport.cs')) -ErrorAction Stop
    } catch {
        # Add-Type loads the complete assembly before reporting a previously
        # cached framing type. Only tolerate that exact case with Client loaded.
        if($_.FullyQualifiedErrorId -notlike 'TYPE_ALREADY_EXISTS,*' -or !('Jre8Bos.SdUpload.Client' -as [type])){throw}
    }
}
$connection=$null; $client=$null; $activeReceiver=$false
try {
    $connection=[IO.Ports.SerialPort]::new($PortName,$Baud,[IO.Ports.Parity]::None,8,[IO.Ports.StopBits]::One)
    $connection.Handshake=[IO.Ports.Handshake]::None
    $connection.DtrEnable=$true; $connection.RtsEnable=$true
    $connection.ReadTimeout=10000; $connection.WriteTimeout=2000; $connection.ReadBufferSize=65536
    $connection.Open(); $connection.BaseStream.ReadTimeout=10000
    $client=[Jre8Bos.SdUpload.Client]::new($connection.BaseStream,$MaxRetries,5)
    if($Cancel) {
        $client.Cancel();Wait-SdUploadPrompt $connection | Out-Null
        Write-Output 'Receiver closed. A transfer that already committed remains saved.'; return
    }
    $command='SDRECV '+$Destination+$(if($Replace){' /Y'}else{''})+"`r"
    $connection.DiscardInBuffer()
    foreach($ch in $command.ToCharArray()) {$connection.Write([string]$ch); Start-Sleep -Milliseconds 12}
    [Jre8Bos.VeraFlash.Wire]::Marker($connection.BaseStream,"J8SD1 READY`n")
    $activeReceiver=$true
    $timer=[Diagnostics.Stopwatch]::StartNew()
    $checksum=$client.Upload($bytes)
    $activeReceiver=$false
    if($NoReadback) {
        Wait-SdUploadPrompt $connection | Out-Null
        Write-Output ('Saved {0} bytes to {1}; transfer CRC32 {2:X8} (stored readback skipped).' -f $bytes.Length,$Destination,$checksum)
    } else {
        Confirm-SdUploadStoredFile $connection $Destination $checksum
        Write-Output ('Saved and verified {0} bytes to {1}; CRC32 {2:X8} ({3:N1} seconds, including readback).' -f $bytes.Length,$Destination,$checksum,$timer.Elapsed.TotalSeconds)
    }
} finally {
    if($activeReceiver -and $client){try{$client.Cancel();Wait-SdUploadPrompt $connection | Out-Null}catch{Write-Warning 'Cancellation/shell recovery was not confirmed; check the board prompt and destination CRC.'}}
    if($connection){$connection.Dispose()}
}
