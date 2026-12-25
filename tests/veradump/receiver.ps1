param([Parameter(Mandatory=$true)][string]$FixtureRoot)
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
if(!('Jre8Bos.VeraFlash.Wire' -as [type])) { Add-Type -Path (Join-Path $repo 'scripts/utils/vera_flash_transport.cs') }
function Check([bool]$Value,[string]$Message) { if(!$Value) { throw $Message } }
function Decode([byte[]]$Bytes) {
    $s=[IO.MemoryStream]::new($Bytes,$false)
    try { return [Jre8Bos.VeraFlash.Wire]::Read($s) } finally { $s.Dispose() }
}
function Reject([scriptblock]$Action) {
    $caught=$false
    try { & $Action | Out-Null }
    catch [IO.InvalidDataException] { $caught=$true }
    catch [IO.EndOfStreamException] { $caught=$true }
    if(!$caught) { throw 'Expected protocol rejection did not occur.' }
}
Check ([Jre8Bos.VeraFlash.Wire]::Crc([Text.Encoding]::ASCII.GetBytes('123456789'),9) -eq 0xcbf43926L) 'Published CRC32 check failed.'
# Run the actual PowerShell control writer against an in-memory port, including
# its default empty payload and FIFO-sized chunking. No serial device is opened.
if(!('VeraFlashTestPort' -as [type])) {
    Add-Type @'
using System;
using System.IO;
public sealed class VeraFlashTestPort {
    public readonly MemoryStream Bytes=new MemoryStream();
    public int Writes;
    public void Write(byte[] bytes,int offset,int length) {
        if(length>8) throw new InvalidOperationException("Control chunk exceeds FIFO policy");
        Bytes.Write(bytes,offset,length); Writes++;
    }
}
'@
}
$tokens=$null; $parseErrors=$null
$ast=[Management.Automation.Language.Parser]::ParseFile((Join-Path $repo 'scripts/utils/vera_flash_backup.ps1'),[ref]$tokens,[ref]$parseErrors)
Check (!$parseErrors.Count) 'PC receiver script syntax failed.'
$writer=$ast.Find({param($node) $node -is [Management.Automation.Language.FunctionDefinitionAst] -and $node.Name -eq 'Send-Control'},$true)
Check ($null -ne $writer) 'Control writer missing.'
. ([scriptblock]::Create($writer.Extent.Text))
$script:port=New-Object VeraFlashTestPort
try {
    Send-Control 17 0x12345678
    $request=New-Object byte[] 8
    [Jre8Bos.VeraFlash.Wire]::Put32($request,0,499); [Jre8Bos.VeraFlash.Wire]::Put32($request,4,769)
    Send-Control 16 0 $request
    Send-Control 20 0
    $script:port.Bytes.Position=0
    $ack=[Jre8Bos.VeraFlash.Wire]::Read($script:port.Bytes)
    $begin=[Jre8Bos.VeraFlash.Wire]::Read($script:port.Bytes)
    $open=[Jre8Bos.VeraFlash.Wire]::Read($script:port.Bytes)
    Check ($ack.Type -eq 17 -and $ack.Sequence -eq 0x12345678 -and !$ack.Payload.Length) 'Actual ACK writer failed.'
    Check ($begin.Type -eq 16 -and [Jre8Bos.VeraFlash.Wire]::Get32($begin.Payload,4) -eq 769) 'Actual BEGIN writer failed.'
    Check ($open.Type -eq 20 -and !$open.Payload.Length -and $script:port.Writes -eq 7) 'Actual OPEN writer/chunking failed.'
} finally { $script:port.Bytes.Dispose(); $script:port=$null }
Write-Output 'PASS: actual PC control writer produces correct binary ACK/BEGIN/OPEN packets in bounded chunks'
foreach($board in @('6502','z80')) {
    $path=Join-Path $FixtureRoot "$board/success.bin"
    $wire=[IO.File]::OpenRead($path); $output=[IO.MemoryStream]::new()
    $session=[Jre8Bos.VeraFlash.Session]::new($output,499,769)
    $frames=@(); $duplicates=0
    try {
        while($wire.Position -lt $wire.Length) {
            $frame=[Jre8Bos.VeraFlash.Wire]::Read($wire); $frames+=,$frame
            if(!$session.Accept($frame)) { ++$duplicates }
        }
        Check ($session.Complete -and $session.Received -eq 769 -and $duplicates -eq 4) 'Guest session/retry completion failed.'
        $bytes=$output.ToArray()
        for($n=0;$n -lt $bytes.Length;++$n) {
            $address=499+$n
            Check ($bytes[$n] -eq ((($address*37) -bxor ($address -shr 8) -bxor 0xa5) -band 255)) 'Captured binary differs from independent flash pattern.'
        }
        Check ($session.ImageCrc -eq [Jre8Bos.VeraFlash.Wire]::Crc($bytes,$bytes.Length)) 'End-to-end CRC failed.'
        Check ($bytes -contains 10 -and $bytes -contains 13 -and $bytes -contains 0 -and $bytes -contains 255) 'Binary byte coverage missing.'
        [IO.File]::WriteAllBytes((Join-Path $FixtureRoot "$board/received.bin"),$bytes)
        # Bad wire CRC, truncation, and oversized untrusted lengths.
        $encoded=[Jre8Bos.VeraFlash.Wire]::Encode(2,1,$frames[2].Payload)
        $damaged=[byte[]]$encoded.Clone(); $damaged[$damaged.Length-1]=$damaged[$damaged.Length-1] -bxor 1
        Reject { Decode $damaged }
        Reject { Decode ([byte[]]$encoded[0..($encoded.Length-2)]) }
        $damaged=[byte[]]$encoded.Clone(); $damaged[10]=255
        Reject { Decode $damaged }
        $noise=[Text.Encoding]::ASCII.GetBytes('old shell text')+$encoded
        Check ((Decode $noise).Sequence -eq 1) 'Frame resynchronization failed.'
        # CRC-valid but semantically wrong addresses/sequences/footers must
        # fail without appending their bytes to the destination.
        $scratch=[IO.MemoryStream]::new(); $other=[Jre8Bos.VeraFlash.Session]::new($scratch,499,769)
        try {
            Reject { $other.Accept($frames[2]) }
            [void]$other.Accept($frames[0])
            $changed=[byte[]]$frames[2].Payload.Clone(); $changed[0]=$changed[0] -bxor 1
            $invalid=Decode ([Jre8Bos.VeraFlash.Wire]::Encode(2,1,$changed))
            Reject { $other.Accept($invalid) }
            Check ($scratch.Length -eq 0) 'Rejected packet changed output.'
            [void]$other.Accept($frames[2])
            $changed=[byte[]]$frames[2].Payload.Clone(); $changed[4]=$changed[4] -bxor 1
            $invalid=Decode ([Jre8Bos.VeraFlash.Wire]::Encode(2,1,$changed))
            Reject { $other.Accept($invalid) }
            Reject { $other.Accept($frames[$frames.Count-1]) }
            Check ($scratch.Length -eq 256) 'Rejected retry/footer changed output.'
        } finally { $scratch.Dispose() }
        # Same encoded control frames used by the real receiver, including
        # zero-length ACK and an eight-byte BEGIN range.
        $ack=Decode ([Jre8Bos.VeraFlash.Wire]::Encode(17,0x12345678,[byte[]]@()))
        Check ($ack.Type -eq 17 -and $ack.Sequence -eq 0x12345678 -and !$ack.Payload.Length) 'Control encoding failed.'
        Write-Output "PASS: $board receiver interoperability, retries, binary bytes, CRC and strict range/sequence/footer checks"
    } finally { $wire.Dispose(); $output.Dispose() }
}
foreach($board in @('6502','z80')) {
    $wire=[IO.File]::OpenRead((Join-Path $FixtureRoot "$board/long-range.bin"))
    $output=[IO.MemoryStream]::new(); $session=[Jre8Bos.VeraFlash.Session]::new($output,0x1ff80,65793)
    try {
        while($wire.Position -lt $wire.Length) { [void]$session.Accept([Jre8Bos.VeraFlash.Wire]::Read($wire)) }
        Check ($session.Complete -and $session.Received -eq 65793 -and $session.NextSequence -eq 259) 'Long transfer counter/sequence failed.'
        $bytes=$output.ToArray()
        for($n=0;$n -lt $bytes.Length;++$n) {
            $address=0x1ff80+$n
            Check ($bytes[$n] -eq ((($address*37) -bxor ($address -shr 8) -bxor 0xa5) -band 255)) 'Long transfer address carry failed.'
        }
        Write-Output "PASS: $board receiver reconstructs >64 KiB across flash-address and packet-255 boundaries"
    } finally { $wire.Dispose(); $output.Dispose() }
}
# Compare complete fast-rate packet streams with the default-rate streams
# already reconstructed and checked against the independent flash pattern.
foreach($board in @('6502','z80')) {
    foreach($fast in @('57600-success','115200-success','115200-long-range')) {
        $baseline=if($fast -like '*long-range'){'long-range'}else{'success'}
        $actual=(Get-FileHash -LiteralPath (Join-Path $FixtureRoot "$board/$fast.bin")).Hash
        $expected=(Get-FileHash -LiteralPath (Join-Path $FixtureRoot "$board/$baseline.bin")).Hash
        Check ($actual -eq $expected) "$board $fast packet stream differs from the independently verified baseline."
    }
    Write-Output "PASS: $board faster-rate packet streams match verified default-rate receiver inputs"
}
# Existing destinations and incomplete backups are protected before opening a
# serial port or prompting for JP1. This invokes the real entry script.
$guard=Join-Path $FixtureRoot 'preserve.bin'
[IO.File]::WriteAllBytes($guard,[byte[]](1,2,3))
foreach($suffix in @('','.partial','.json')) {
    $candidate=Join-Path $FixtureRoot ('guard'+$suffix.Replace('.','-')+'.bin')
    $existing=$candidate+$suffix
    [IO.File]::WriteAllBytes($existing,[byte[]](1,2,3))
    $before=(Get-FileHash -LiteralPath $existing).Hash; $caught=$false
    try { & (Join-Path $repo 'scripts/utils/vera_flash_backup.ps1') -Port 'NOT_A_PORT' -OutFile $candidate }
    catch { if($_.Exception.Message -notmatch 'Refusing to overwrite') { throw }; $caught=$true }
    Check ($caught -and (Get-FileHash -LiteralPath $existing).Hash -eq $before) 'Existing backup was not protected.'
}
Write-Output 'PASS: receiver refuses existing destination, partial backup and metadata before serial access'
