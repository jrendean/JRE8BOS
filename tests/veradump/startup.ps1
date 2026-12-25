param([string]$TestRoot)
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
if(!$TestRoot) { $TestRoot=Join-Path $repo ('output/tests/veradump-startup/'+[guid]::NewGuid().ToString('N')) }
New-Item -ItemType Directory -Path $TestRoot -Force | Out-Null
function Check([bool]$Value,[string]$Message) { if(!$Value) { throw $Message } }
$receiver=Join-Path $repo 'scripts/utils/vera_flash_backup.ps1'
# Exercise the actual entry point and -Port alias. This name is deliberately
# invalid for Windows serial hardware, so Open must fail without touching a board.
$target=Join-Path $TestRoot 'failed-open.bin'
foreach($attempt in 1..2) {
    $caught=$false
    try { & $receiver -Port 'VERADUMP_NO_SUCH_PORT' -OutFile $target }
    catch {
        Check ($_.Exception.Message -match 'Open' -and $_.Exception.Message -notmatch 'PortName cannot be empty') 'Port parameter was cleared before Open.'
        $caught=$true
    }
    Check $caught 'Expected invalid-port failure.'
    Check (!(Test-Path -LiteralPath ($target+'.partial'))) 'Failed port startup left a blocking partial file.'
}

# For the post-open path, replace only the external serial constructor in a
# private copy. All parameter binding, file ownership, prompts, catches and
# cleanup run through the production entry script unchanged.
if(!('VeraStartupPort' -as [type])) {
    Add-Type @'
using System.IO;
public sealed class VeraStartupStream : MemoryStream {
    public override bool CanTimeout { get { return true; } }
    public override int ReadTimeout { get; set; }
}
public sealed class VeraStartupPort {
    public string PortName;
    public object Handshake;
    public bool DtrEnable, RtsEnable, IsOpen, Disposed;
    public int ReadTimeout, WriteTimeout, ReadBufferSize;
    public readonly VeraStartupStream BaseStream = new VeraStartupStream();
    public void Open() { IsOpen=true; }
    public void Dispose() { Disposed=true; IsOpen=false; BaseStream.Dispose(); }
}
'@
}
function New-VeraStartupPort([string]$Name,[int]$BaudRate) {
    Check ($Name -eq 'COM3' -and $BaudRate -eq 38400) 'Serial constructor did not receive the requested port and baud.'
    $global:Jre8BosVeraStartupFixture.Port=New-Object VeraStartupPort
    $global:Jre8BosVeraStartupFixture.Port.PortName=$Name
    return $global:Jre8BosVeraStartupFixture.Port
}
function Read-Host([string]$Prompt) {
    Check ($global:Jre8BosVeraStartupFixture.Port.IsOpen -and (Test-Path -LiteralPath ($global:Jre8BosVeraStartupFixture.Target+'.partial'))) 'Startup fixture did not reach the owned-file phase.'
    throw [OperationCanceledException]::new('VERA_STARTUP_CANCEL_TEST')
}
$sandbox=Join-Path $TestRoot 'receiver with spaces'
New-Item -ItemType Directory -Path $sandbox -Force | Out-Null
$source=[IO.File]::ReadAllText($receiver)
$constructor='$script:port=[IO.Ports.SerialPort]::new($PortName,$Baud,[IO.Ports.Parity]::None,8,[IO.Ports.StopBits]::One)'
Check ($source.Contains($constructor)) 'Serial constructor changed; update the external-I/O fixture.'
$source=$source.Replace($constructor,'$script:port=New-VeraStartupPort $PortName $Baud')
$entry=Join-Path $sandbox 'scripts/utils/vera_flash_backup.ps1'
New-Item -ItemType Directory -Force (Split-Path $entry -Parent) | Out-Null
[IO.File]::WriteAllText($entry,$source)
foreach($relative in @('utils/vera_flash_transport.cs','common/raycast_serial.ps1')) {
    $target=Join-Path $sandbox "scripts/$relative"
    New-Item -ItemType Directory -Force (Split-Path $target -Parent) | Out-Null
    Copy-Item -LiteralPath (Join-Path $repo "scripts/$relative") -Destination $target
}
$global:Jre8BosVeraStartupFixture=[pscustomobject]@{Target=(Join-Path $TestRoot 'failed-prompt.bin');Port=$null}
try {
    foreach($attempt in 1..2) {
        $caught=$false
        try { & $entry -Port COM3 -OutFile $global:Jre8BosVeraStartupFixture.Target }
        catch {
            if($_.Exception.Message -notmatch 'VERA_STARTUP_CANCEL_TEST') { throw ('Unexpected post-open startup failure: '+$_.Exception.ToString()) }
            $caught=$true
        }
        Check ($caught -and $global:Jre8BosVeraStartupFixture.Port.Disposed -and !$global:Jre8BosVeraStartupFixture.Port.IsOpen) 'Startup failure did not close its serial port.'
        Check (!(Test-Path -LiteralPath ($global:Jre8BosVeraStartupFixture.Target+'.partial'))) 'Cancelled startup left a blocking empty partial.'
    }
} finally { Remove-Variable -Name Jre8BosVeraStartupFixture -Scope Global }
Write-Output 'PASS: actual -Port binding survives connection initialization; failed Open and post-open startup can retry without blocking partial files; ports are disposed'
Write-Output "Startup evidence: $TestRoot"
