param([Parameter(Mandatory=$true)][string]$FixtureRoot)
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
function Check([bool]$Value,[string]$Message) { if(!$Value) { throw $Message } }
if(!('VeraCompatMockPort' -as [type])) {
    Add-Type @'
using System;
public sealed class VeraCompatMockPort {
    public object Handshake;
    public bool DtrEnable,RtsEnable,IsOpen,Disposed;
    public int ReadTimeout,WriteTimeout,ReadBufferSize;
    public string[] Replies;
    string pending="";
    int next;
    public void Open() { IsOpen=true; }
    public void DiscardInBuffer() { pending=""; }
    public void Write(string value) {
        if(value=="\r") {
            if(next>=Replies.Length) throw new InvalidOperationException("Unexpected shell command");
            pending+=Replies[next++];
        }
    }
    public string ReadExisting() { string value=pending; pending=""; return value; }
    public void Dispose() { Disposed=true; IsOpen=false; }
}
'@
}
function New-VeraCompatMockPort([string]$Name,[int]$BaudRate) {
    Check ($Name -eq 'COM3' -and $BaudRate -eq 38400) 'Requested port/baud binding changed.'
    $global:Jre8BosVeraCompatFixture.Port=New-Object VeraCompatMockPort
    $global:Jre8BosVeraCompatFixture.Port.Replies=$global:Jre8BosVeraCompatFixture.Replies
    return $global:Jre8BosVeraCompatFixture.Port
}
$sandbox=Join-Path $FixtureRoot 'pc capture with spaces'
New-Item -ItemType Directory -Force $sandbox | Out-Null
$source=[IO.File]::ReadAllText((Join-Path $repo 'scripts/utils/capture_vera_compat.ps1'))
$constructor='$script:port=[IO.Ports.SerialPort]::new($PortName,$Baud,[IO.Ports.Parity]::None,8,[IO.Ports.StopBits]::One)'
Check ($source.Contains($constructor)) 'Capture constructor changed; update the external-I/O fixture.'
$entry=Join-Path $sandbox 'scripts/utils/capture_vera_compat.ps1'
New-Item -ItemType Directory -Force (Split-Path $entry -Parent) | Out-Null
[IO.File]::WriteAllText($entry,$source.Replace($constructor,'$script:port=New-VeraCompatMockPort $PortName $Baud'))
foreach($relative in @('common/raycast_serial.ps1','utils/vera_compat_report.ps1','utils/vera_flash_transport.cs')) {
    $target=Join-Path $sandbox "scripts/$relative"
    New-Item -ItemType Directory -Force (Split-Path $target -Parent) | Out-Null
    Copy-Item -LiteralPath (Join-Path $repo "scripts/$relative") -Destination $target
}
$first=[IO.File]::ReadAllText((Join-Path $FixtureRoot '6502/report-1.txt'))
$second=[IO.File]::ReadAllText((Join-Path $FixtureRoot '6502/report-2.txt'))
$global:Jre8BosVeraCompatFixture=[pscustomobject]@{Port=$null;Replies=[string[]]@($first,$second,"DIR`r`n7 entries`r`nA:\>`r`n")}
try {
    $target=Join-Path $sandbox 'success.json'
    & $entry -Port COM3 -OutFile $target -CompareWith (Join-Path $FixtureRoot '6502/reference.json')
    $record=Get-Content -LiteralPath $target -Raw | ConvertFrom-Json
    Check ($record.repeat_matches -and $record.directory_passed -and !$record.comparison.Count -and $record.report.restored) 'Actual PC capture did not validate repeated reports/DIR/reference.'
    Check ($record.report.records[3].values.Count -eq 6 -and $record.report.records[3].values[0] -eq 0) 'Capture JSON arrays do not round-trip.'
    Check ($global:Jre8BosVeraCompatFixture.Port.Disposed -and (Test-Path -LiteralPath ($target+'.serial.txt'))) 'Successful capture leaked port or omitted serial evidence.'
    $target=Join-Path $sandbox 'damaged.json'
    $global:Jre8BosVeraCompatFixture.Replies=[string[]]@($first.Replace('SPI 36 06','SPI 36 07'))
    $caught=$false
    try { & $entry -Port COM3 -OutFile $target } catch { $caught=$true }
    Check ($caught -and $global:Jre8BosVeraCompatFixture.Port.Disposed -and !(Test-Path -LiteralPath $target)) 'Damaged capture published a report or leaked the serial port.'
    Check (Test-Path -LiteralPath ($target+'.serial.txt')) 'Damaged capture lost its raw evidence.'
} finally { Remove-Variable -Name Jre8BosVeraCompatFixture -Scope Global }
Write-Output 'PASS: actual PC capture entry, repeated reports, DIR, reference comparison, JSON round-trip, damaged-report evidence and port cleanup'
