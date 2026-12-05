param([Parameter(Mandatory=$true)][string]$Destination)
$ErrorActionPreference='Stop'
New-Item -ItemType Directory -Force -Path $Destination | Out-Null
# Original deterministic four-voice probe, not a copied commercial module.
$bytes=New-Object byte[] (1084+1024+256)
[Text.Encoding]::ASCII.GetBytes('JRE8BOS PCM PROBE').CopyTo($bytes,0)
[Text.Encoding]::ASCII.GetBytes('M.K.').CopyTo($bytes,1080)
$bytes[950]=1;$bytes[43]=128;$bytes[45]=64;$bytes[49]=128
$periods=@(428,339,285,214)
foreach($row in @(0,8)) {for($voice=0;$voice -lt 4;$voice++) {
    $period=$periods[$voice];$at=1084+$row*16+$voice*4
    $bytes[$at]=($period -shr 8) -band 15;$bytes[$at+1]=$period -band 255;$bytes[$at+2]=16
}}
$bytes[1084+60*16+2]=15 # F00: 7.2 seconds of four-voice playback.
for($i=0;$i -lt 256;$i++) {$sample=[int][Math]::Round(100*[Math]::Sin(2*[Math]::PI*$i/32));$bytes[2108+$i]=($sample+256) -band 255}
[IO.File]::WriteAllBytes((Join-Path $Destination 'PROBE.MOD'),$bytes)
# Same audio in a bank-sized file: unused sample 2 owns the silent padding.
# This stays within the player's strict trailer limit without changing voices.
$bankFit=New-Object byte[] 16384
[Array]::Copy($bytes,$bankFit,$bytes.Length)
$bankWords=($bankFit.Length-$bytes.Length)/2
$bankFit[72]=[byte]($bankWords -shr 8);$bankFit[73]=[byte]($bankWords -band 255)
[IO.File]::WriteAllBytes((Join-Path $Destination 'BANKFIT.MOD'),$bankFit)
$stress=$bytes.Clone();$stress[1084+60*16+2]=0;$stress[950]=4
[IO.File]::WriteAllBytes((Join-Path $Destination 'STRESS.MOD'),$stress)
$pan=$bytes.Clone()
[Array]::Clear($pan,1084,1024)
for($slot=0;$slot -lt 4;$slot++) {
    foreach($row in @((8*$slot),(8*$slot+6))) {
        for($voice=0;$voice -lt 4;$voice++) {$pan[1084+$row*16+$voice*4+2]=12}
    }
    $at=1084+$slot*8*16+$slot*4
    $pan[$at]=1;$pan[$at+1]=172 # period 428
    $pan[$at+2]=28;$pan[$at+3]=64 # instrument 1, C40
}
$pan[1084+32*16+2]=15 # F00 after four separated L,R,R,L notes.
[IO.File]::WriteAllBytes((Join-Path $Destination 'PAN.MOD'),$pan)
$exact=New-Object byte[] 65535
[Array]::Copy($bytes,$exact,$bytes.Length)
$exact[42]=0x7B;$exact[43]=0xE1 # 63,426 sample bytes + pattern/header + one trailer byte.
for($i=0;$i -lt 63426;$i++) {$exact[2108+$i]=$bytes[2108+($i -band 255)]}
[IO.File]::WriteAllBytes((Join-Path $Destination 'EXACT.MOD'),$exact)
$bytes[1086]=23 # Unsupported effect 7 must be rejected before audio starts.
[IO.File]::WriteAllBytes((Join-Path $Destination 'BADFX.MOD'),$bytes)
[IO.File]::WriteAllBytes((Join-Path $Destination 'SHORT.MOD'),$bytes[0..1079])
[IO.File]::WriteAllBytes((Join-Path $Destination 'BIG.MOD'),(New-Object byte[] 65536))
[IO.File]::WriteAllBytes((Join-Path $Destination 'TOOBIG.MOD'),(New-Object byte[] 262141))
