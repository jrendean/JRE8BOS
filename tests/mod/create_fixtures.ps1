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
$bytes[1086]=19 # Unsupported effect 3 must be rejected before audio starts.
[IO.File]::WriteAllBytes((Join-Path $Destination 'BADFX.MOD'),$bytes)
[IO.File]::WriteAllBytes((Join-Path $Destination 'SHORT.MOD'),$bytes[0..1079])
[IO.File]::WriteAllBytes((Join-Path $Destination 'BIG.MOD'),(New-Object byte[] 65536))
