[CmdletBinding(DefaultParameterSetName='Dump')]
param(
    [Parameter(Mandatory=$true)][Alias('Port')][ValidateNotNullOrEmpty()][string]$PortName,
    [Parameter(Mandatory=$true,ParameterSetName='Dump')][string]$OutFile,
    [Parameter(ParameterSetName='Dump')][uint32]$Start=0,
    [Parameter(ParameterSetName='Dump')][uint32]$Length=0,
    [Parameter(ParameterSetName='Dump')][string]$CompareWith,
    [Parameter(ParameterSetName='Dump')][string]$AppCommand='VERADUMP',
    [Parameter(Mandatory=$true,ParameterSetName='Finish')][switch]$Finish,
    [ValidateRange(1200,115200)][int]$Baud=38400,
    [ValidateSet(0,38400,57600,115200)][int]$TransferBaud=0,
    [ValidateRange(1,20)][int]$MaxRetries=5
)
$ErrorActionPreference='Stop'
if(!('Jre8Bos.VeraFlash.Wire' -as [type])) {
    Add-Type -Path (Join-Path $PSScriptRoot 'vera_flash_transport.cs')
}
. (Join-Path $PSScriptRoot '../common/raycast_serial.ps1')
function Send-Control([byte]$Type,[uint32]$Sequence,[byte[]]$Payload=@()) {
    $bytes=[Jre8Bos.VeraFlash.Wire]::Encode($Type,$Sequence,$Payload)
    # Small control messages must also fit slower guests' real UART FIFO.
    for($offset=0;$offset -lt $bytes.Length;$offset+=8) {
        $script:port.Write($bytes,$offset,[Math]::Min(8,$bytes.Length-$offset))
        Start-Sleep -Milliseconds 5
    }
}
function Restore-Sd {
    Read-Host 'OPEN JP1 to restore the SD card, then press Enter' | Out-Null
    for($attempt=0;$attempt -lt $MaxRetries;++$attempt) {
        Send-Control 20 0
        try {
            [Jre8Bos.VeraFlash.Wire]::Marker($script:port.BaseStream,"VERADUMP1 DONE`n")
            $script:port.BaudRate=$Baud
            return
        }
        catch [TimeoutException] { if($attempt+1 -eq $MaxRetries) { throw } }
    }
}
function Switch-TransferBaud {
    if(!$TransferBaud -or $TransferBaud -eq $Baud) { return }
    Send-Control 21 0 ([byte[]]@([byte](115200/$TransferBaud)))
    [Jre8Bos.VeraFlash.Wire]::Marker($script:port.BaseStream,"VERADUMP1 BAUD_SWITCH`n")
    $script:port.BaudRate=$TransferBaud
    # Allow the guest to drain its last stop bit and set its divisor before
    # the first probe. Every later probe is safe to repeat at the new speed.
    Start-Sleep -Milliseconds 50
    for($attempt=0;$attempt -lt $MaxRetries;++$attempt) {
        Send-Control 22 0
        try { [Jre8Bos.VeraFlash.Wire]::Marker($script:port.BaseStream,"VERADUMP1 BAUD_READY`n"); return }
        catch [TimeoutException] { if($attempt+1 -eq $MaxRetries) { throw } }
    }
}
# PowerShell variable names are case-insensitive. Keep the requested port name
# distinct from the shared transport helper's $script:port connection object.
$file=$null; $resident=$false; $released=$false; $script:port=$null
$ownsPartial=$false; $transferRequested=$false
try {
    if(!$Finish) {
        if($AppCommand -match '[\r\n]' -or !$AppCommand.Trim()) { throw 'AppCommand must be one shell command.' }
        $target=[IO.Path]::GetFullPath($OutFile); $partial=$target+'.partial'; $metadata=$target+'.json'
        foreach($path in @($target,$partial,$metadata)) { if(Test-Path -LiteralPath $path) { throw "Refusing to overwrite $path" } }
        if($CompareWith) { $reference=(Resolve-Path -LiteralPath $CompareWith).Path }
        $parent=Split-Path $target -Parent
        if(!(Test-Path -LiteralPath $parent)) { New-Item -ItemType Directory -Path $parent -Force | Out-Null }
    }
    $script:port=[IO.Ports.SerialPort]::new($PortName,$Baud,[IO.Ports.Parity]::None,8,[IO.Ports.StopBits]::One)
    $script:port.Handshake=[IO.Ports.Handshake]::None
    $script:port.DtrEnable=$true; $script:port.RtsEnable=$true
    $script:port.ReadTimeout=10000; $script:port.WriteTimeout=2000; $script:port.ReadBufferSize=65536
    $script:port.Open(); $script:port.BaseStream.ReadTimeout=10000
    if($Finish) {
        if($TransferBaud) { $script:port.BaudRate=$TransferBaud }
        $resident=$true; Send-Control 19 0
        Restore-Sd; $released=$true
        Write-Output 'JP1 restoration confirmed; application returned to the shell.'
        return
    }
    # Reserve the destination only after the port opens. Failed initialization
    # must not leave an empty file that blocks an otherwise identical retry.
    $file=[IO.File]::Open($partial,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
    $ownsPartial=$true
    $session=[Jre8Bos.VeraFlash.Session]::new($file,$Start,$Length)
    Read-Host 'Leave JP1 OPEN and put the board at its shell prompt. Press Enter to launch VERADUMP' | Out-Null
    $script:port.DiscardInBuffer()
    Send-Console ($AppCommand+"`r")
    [Jre8Bos.VeraFlash.Wire]::Marker($script:port.BaseStream,'VERADUMP1 READY')
    $resident=$true
    Switch-TransferBaud
    Read-Host 'CLOSE JP1 to select flash, then press Enter to start the read-only backup' | Out-Null
    $request=New-Object byte[] 8
    [Jre8Bos.VeraFlash.Wire]::Put32($request,0,$Start)
    [Jre8Bos.VeraFlash.Wire]::Put32($request,4,$Length)
    $transferRequested=$true
    Send-Control 16 0 $request
    $failures=0; $timer=[Diagnostics.Stopwatch]::StartNew()
    while(!$session.Complete) {
        try {
            $frame=[Jre8Bos.VeraFlash.Wire]::Read($script:port.BaseStream)
            $progress=$session.Accept($frame)
        } catch [IO.InvalidDataException] {
            if(++$failures -gt $MaxRetries) { throw }
            Write-Warning 'Damaged or unexpected packet; requesting retransmission.'
            if($session.HasHeader) { Send-Control 18 $session.NextSequence } else { Send-Control 16 0 $request }
            continue
        } catch [TimeoutException] {
            if(++$failures -gt $MaxRetries) { throw }
            if($session.HasHeader) { Send-Control 18 $session.NextSequence } else { Send-Control 16 0 $request }
            continue
        }
        Send-Control 17 $frame.Sequence
        if($progress) { $failures=0 } elseif(++$failures -gt $MaxRetries) { throw 'Repeated packets without progress.' }
        if($session.Length) {
            Write-Progress -Activity "VERA flash backup ($($session.Jedec))" -Status "$($session.Received) / $($session.Length) bytes" -PercentComplete (100.0*$session.Received/$session.Length)
        }
    }
    $timer.Stop() # Exclude the human JP1-restoration wait from transfer time.
    # A footer ACK may itself be lost. Repeat it while waiting for the safe
    # jumper-restoration marker; the guest remains resident until CMD_OPEN.
    for($attempt=0;$attempt -lt $MaxRetries;++$attempt) {
        try { [Jre8Bos.VeraFlash.Wire]::Marker($script:port.BaseStream,'VERADUMP1 OPEN_JP1'); break }
        catch [TimeoutException] { if($attempt+1 -eq $MaxRetries) { throw }; Send-Control 17 $session.NextSequence }
    }
    Restore-Sd; $released=$true
    $file.Dispose(); $file=$null
    $hash=(Get-FileHash -LiteralPath $partial -Algorithm SHA256).Hash
    if($CompareWith -and ((Get-Item -LiteralPath $reference).Length -ne $session.Received -or
       (Get-FileHash -LiteralPath $reference -Algorithm SHA256).Hash -ne $hash)) {
        throw "Backup differs from $reference; received bytes remain at $partial"
    }
    [IO.File]::Move($partial,$target)
    $ownsPartial=$false
    $record=[ordered]@{protocol=1;port=$PortName;baud=$(if($TransferBaud){$TransferBaud}else{$Baud});console_baud=$Baud;jedec=$session.Jedec;flash_bytes=$session.FlashSize;
        start=$session.Start;bytes=$session.Received;crc32=('{0:X8}' -f $session.ImageCrc);sha256=$hash;
        compared_with=$CompareWith;utc=[DateTime]::UtcNow.ToString('o');seconds=$timer.Elapsed.TotalSeconds;timing_scope='transfer'}
    $json=[Text.Encoding]::UTF8.GetBytes(($record | ConvertTo-Json))
    $meta=[IO.File]::Open($metadata,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
    try { $meta.Write($json,0,$json.Length) } finally { $meta.Dispose() }
    Write-Progress -Activity 'VERA flash backup' -Completed
    Write-Output "Saved $($session.Received) bytes to $target"
    Write-Output "SHA-256: $hash"
    Write-Output ('Transfer: {0:F2} seconds, {1:F0} bytes/second (excludes jumper wait)' -f $timer.Elapsed.TotalSeconds,($session.Received/$timer.Elapsed.TotalSeconds))
    if($CompareWith) { Write-Output 'PASS: both independent flash reads match.' }
} catch {
    $failure=$_
    if($resident -and !$released -and $script:port -and $script:port.IsOpen) {
        try { Send-Control 19 0; Restore-Sd; $released=$true } catch { }
    }
    throw $failure
} finally {
    try { if($file) { $file.Dispose() } }
    finally {
        try {
            if($ownsPartial -and !$transferRequested -and [IO.File]::Exists($partial)) {
                if(([IO.FileInfo]$partial).Length -eq 0) { [IO.File]::Delete($partial) }
            }
        } finally {
            if($script:port) {
                try {
                    if($resident -and !$released -and $script:port.IsOpen) {
                        try { Send-Control 19 0 } catch { }
                        Write-Warning "Application stays resident. Open JP1, then run this script with -Port $PortName -Baud $Baud -TransferBaud $TransferBaud -Finish. If baud negotiation failed, also try -TransferBaud 0."
                    }
                } finally { $script:port.Dispose() }
            }
        }
    }
}
