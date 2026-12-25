$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
if(!('Jre8Bos.VeraFlash.Wire' -as [type])) { Add-Type -Path (Join-Path $repo 'scripts/utils/vera_flash_transport.cs') }
function Check([bool]$Value,[string]$Message) { if(!$Value) { throw $Message } }
if(!('VeraBaudPort' -as [type])) {
    Add-Type @'
using System;
using System.IO;
using System.Text;
public sealed class VeraBaudStream : MemoryStream {
    public long TimeoutAt=-1;
    public VeraBaudStream(string text) : base(Encoding.ASCII.GetBytes(text),false) { }
    public override int ReadByte() {
        if(Position==TimeoutAt) { TimeoutAt=-1; throw new TimeoutException(); }
        return base.ReadByte();
    }
}
public sealed class VeraBaudPort {
    public VeraBaudStream BaseStream;
    public readonly MemoryStream Sent=new MemoryStream();
    public readonly MemoryStream Speeds=new MemoryStream();
    int baud=38400;
    public int BaudRate {
        get { return baud; }
        set {
            if(value!=38400 && BaseStream.Position!=Encoding.ASCII.GetByteCount("VERADUMP1 BAUD_SWITCH\n"))
                throw new InvalidOperationException("Rate changed before complete old-speed marker");
            if(value==38400 && BaseStream.Position!=BaseStream.Length)
                throw new InvalidOperationException("Rate restored before complete DONE marker");
            baud=value;
        }
    }
    public void Write(byte[] bytes,int offset,int count) {
        Sent.Write(bytes,offset,count);
        for(int n=0;n<count;n++) Speeds.WriteByte((byte)(baud/1000));
    }
}
'@
}
$tokens=$null; $errors=$null
$ast=[Management.Automation.Language.Parser]::ParseFile((Join-Path $repo 'scripts/utils/vera_flash_backup.ps1'),[ref]$tokens,[ref]$errors)
Check (!$errors.Count) 'Receiver syntax failed.'
foreach($name in @('Send-Control','Switch-TransferBaud','Restore-Sd')) {
    $node=$ast.Find({param($n) $n -is [Management.Automation.Language.FunctionDefinitionAst] -and $n.Name -eq $name},$true)
    Check ($null -ne $node) "Missing production function $name"
    . ([scriptblock]::Create($node.Extent.Text))
}
function Read-Host([string]$Prompt) { return '' }
$Baud=38400; $MaxRetries=3
foreach($TransferBaud in @(57600,115200)) {
    $script:port=New-Object VeraBaudPort
    $script:port.BaseStream=[VeraBaudStream]::new("VERADUMP1 BAUD_SWITCH`nVERADUMP1 BAUD_READY`nVERADUMP1 DONE`n")
    # Simulate the first new-speed probe timing out. Retrying must not issue
    # another baud switch at the already changed speed.
    $switchBytes=[Text.Encoding]::ASCII.GetByteCount("VERADUMP1 BAUD_SWITCH`n")
    $script:port.BaseStream.TimeoutAt=$switchBytes
    try {
        Switch-TransferBaud
        Check ($script:port.BaudRate -eq $TransferBaud) 'Transfer rate not selected.'
        Restore-Sd
        Check ($script:port.BaudRate -eq $Baud) 'Console rate not restored.'
        $script:port.Sent.Position=0
        $switch=[Jre8Bos.VeraFlash.Wire]::Read($script:port.Sent)
        Check ($switch.Type -eq 21 -and $switch.Payload.Length -eq 1 -and $switch.Payload[0] -eq 115200/$TransferBaud) 'Wrong divisor request.'
        foreach($type in @(22,22,20)) {
            $frame=[Jre8Bos.VeraFlash.Wire]::Read($script:port.Sent)
            Check ($frame.Type -eq $type -and !$frame.Payload.Length -and !$frame.Sequence) 'Wrong probe/recovery sequence.'
        }
        $speeds=$script:port.Speeds.ToArray()
        for($i=0;$i -lt $speeds.Length;$i++) {
            Check ($speeds[$i] -eq [byte][Math]::Floor($(if($i -lt 16){$Baud}else{$TransferBaud})/1000)) 'Control sent at wrong rate.'
        }
    } finally {
        $script:port.BaseStream.Dispose(); $script:port.Sent.Dispose(); $script:port.Speeds.Dispose()
    }
}
# An old app that never acknowledges switching must leave the PC at console
# speed. The default mode sends no negotiation packets at all.
$script:port=New-Object VeraBaudPort
$script:port.BaseStream=[VeraBaudStream]::new('')
try {
    $TransferBaud=0; Switch-TransferBaud
    Check (!$script:port.Sent.Length) 'Default mode unexpectedly negotiated.'
    $TransferBaud=115200; $rejected=$false
    try { Switch-TransferBaud } catch [IO.EndOfStreamException] { $rejected=$true }
    Check ($rejected -and $script:port.BaudRate -eq 38400) 'Missing switch acknowledgement changed host speed.'
} finally {
    $script:port.BaseStream.Dispose(); $script:port.Sent.Dispose(); $script:port.Speeds.Dispose(); $script:port=$null
}
Write-Output 'PASS: production PC baud negotiation, probe retry, marker ordering, original-speed restoration and legacy/default behavior'
