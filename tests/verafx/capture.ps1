param([Parameter(Mandatory=$true)][string]$FixtureRoot)
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
. (Join-Path $repo 'scripts/utils/vera_fx_report.ps1')
if(!('Jre8Bos.VeraFlash.Wire' -as [type])) { Add-Type -Path (Join-Path $repo 'scripts/utils/vera_flash_transport.cs') }
function Check([bool]$Value,[string]$Message) { if(!$Value) { throw $Message } }
if(!('VeraFxMockPort' -as [type])) {
    Add-Type @'
using System;
public sealed class VeraFxMockPort {
    public object Handshake; public bool DtrEnable,RtsEnable,Disposed;
    public int ReadTimeout,WriteTimeout,ReadBufferSize;
    public string[] Replies; public int Next; string pending="";
    public void Open() {} public void DiscardInBuffer() {}
    public void Write(string value) {
        if(value=="\r") { if(Next>=Replies.Length) throw new Exception("Unexpected command"); pending+=Replies[Next++]; }
    }
    public string ReadExisting() { string value=pending;pending="";return value; }
    public void Dispose() { Disposed=true; }
}
'@
}
function New-FxMockPort {
    $global:Jre8BosFxFixture.Port=New-Object VeraFxMockPort
    $global:Jre8BosFxFixture.Port.Replies=$global:Jre8BosFxFixture.Replies
    return $global:Jre8BosFxFixture.Port
}
$sandbox=Join-Path $FixtureRoot 'pc capture with spaces'
$scripts=Join-Path $sandbox 'scripts/utils'
New-Item -ItemType Directory -Force $scripts | Out-Null
$source=[IO.File]::ReadAllText((Join-Path $repo 'scripts/utils/capture_verafx.ps1'))
$constructor='$script:port=[IO.Ports.SerialPort]::new($PortName,38400,[IO.Ports.Parity]::None,8,[IO.Ports.StopBits]::One)'
Check ($source.Contains($constructor)) 'Port constructor changed; update external I/O fixture.'
$entry=Join-Path $scripts 'capture_verafx.ps1'
[IO.File]::WriteAllText($entry,$source.Replace($constructor,'$script:port=New-FxMockPort'))
foreach($relative in @('common/raycast_serial.ps1','utils/vera_fx_report.ps1','utils/vera_flash_transport.cs')) {
    $target=Join-Path $sandbox "scripts/$relative"
    New-Item -ItemType Directory -Force (Split-Path $target -Parent) | Out-Null
    Copy-Item (Join-Path $repo "scripts/$relative") $target
}
$global:Jre8BosFxFixture=[pscustomobject]@{Port=$null;Replies=$null}
try {
    foreach($board in @('6502','z80')) {
        $raw=[IO.File]::ReadAllText((Join-Path $FixtureRoot "$board/serial.txt"))
        $rows=[regex]::Matches($raw,'(?m)^VERAFX2 [^\r\n]+')
        Check ($rows.Count -eq 2) 'Actual guest reports missing.'
        $report=$rows[0].Value+"`r`nA:\>`r`n"
        $parsed=ConvertFrom-VeraFxReport $report
        Check ($(if($board -eq 'z80'){$parsed.z80_matches}else{$parsed.matches})) 'Actual guest result differs.'
        foreach($bad in @($report.Replace('RESTORED','RESTORE-FAILED'),($report+$report),$report.Replace(' 78 ',' ZZ '))) {
            $caught=$false;try { ConvertFrom-VeraFxReport $bad | Out-Null } catch { $caught=$true };Check $caught 'Malformed result accepted.'
        }
        $changed=ConvertFrom-VeraFxReport ($report.Replace(' 12 34 ',' 13 34 '))
        Check (!$changed.matches -and !$changed.z80_matches) 'Changed FX observation hidden.'
        $folder=Join-Path $sandbox "output/sd/$board/DIAG"
        New-Item -ItemType Directory -Force $folder | Out-Null
        Copy-Item (Join-Path $repo "output/sd/$board/DIAG/VERAFX.COM") $folder
        $bytes=[IO.File]::ReadAllBytes((Join-Path $folder 'VERAFX.COM'))
        $crc='{0:X8}' -f [Jre8Bos.VeraFlash.Wire]::Crc($bytes,$bytes.Length)
        $global:Jre8BosFxFixture.Replies=[string[]]@("$crc  DIAG/VERAFX.COM`r`nA:\>`r`n",$report,$report,"7 entries`r`nA:\>`r`n")
        $target=Join-Path $sandbox "$board.json"
        & $entry -Port COM3 -Machine $board -OutFile $target
        $record=Get-Content $target -Raw | ConvertFrom-Json
        Check ($record.repeat_matches -and $record.directory_passed -and
            $(if($board -eq 'z80'){$record.reports[1].z80_matches}else{$record.reports[1].matches}) -and
            $global:Jre8BosFxFixture.Port.Disposed) 'Capture acceptance/cleanup failed.'
        $global:Jre8BosFxFixture.Replies=[string[]]@("00000000  DIAG/VERAFX.COM`r`nA:\>`r`n")
        $caught=$false;try { & $entry -Port COM3 -Machine $board -OutFile (Join-Path $sandbox "$board-wrong.json") } catch { $caught=$true }
        Check ($caught -and $global:Jre8BosFxFixture.Port.Next -eq 1 -and $global:Jre8BosFxFixture.Port.Disposed) 'Wrong file was executed or port leaked.'
    }
} finally { Remove-Variable -Name Jre8BosFxFixture -Scope Global }
Write-Output 'PASS: actual PC FX capture entry, both real guest reports, CRC-only file identity, strict parse, changed results, rejection and port cleanup'
