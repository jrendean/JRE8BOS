param([int[]]$Rate=@(16,20,24,28,32,36,40))
$ErrorActionPreference='Stop'
# Independent fixed-PROBE oracle: no MOD engine, mixer, bank code or native span.
# Exact VERA time, PAL Q8 pitch, two-to-one signed averaging and hard panning.
if(!('Jre8PcmProbeReference' -as [type])) {
Add-Type -TypeDefinition @'
using System;
public static class Jre8PcmProbeReference {
    static readonly int[] wave={0,20,38,56,71,83,92,98,100,98,92,83,71,56,38,20,
        0,-20,-38,-56,-71,-83,-92,-98,-100,-98,-92,-83,-71,-56,-38,-20};
    static readonly int[] period={428,339,285,214};
    public static string Hash(int rate) {
        int factor=((2380278+rate/2)/rate)/2;
        int frames=(int)(180000000L*rate/65536), reset=(int)(24000000L*rate/65536);
        int[] step=new int[4],value=new int[4];
        for(int c=0;c<4;++c) step[c]=(factor+period[c]/2)/period[c];
        uint hash=2166136261U;
        for(int frame=0;frame<frames;++frame) {
            int at=frame>=reset?frame-reset:frame;
            for(int c=0;c<4;++c) {
                int source=(int)((long)at*step[c]/256)%128*2;
                int sample=(wave[source%32]+wave[(source+1)%32])/2;
                value[c]=sample<0?-((-sample+1)/2):sample/2;
            }
            unchecked {
                hash=(hash^(byte)(value[0]+value[3]))*16777619U;
                hash=(hash^(byte)(value[1]+value[2]))*16777619U;
            }
        }
        return hash.ToString("X8");
    }
}
'@
}
foreach($r in $Rate) {
    if($r -lt 1 -or $r -gt 128){throw 'VERA rate must be 1..128'}
    [pscustomobject]@{Rate=$r;Bytes=2*[math]::Floor(180000000L*$r/65536);Hash=[Jre8PcmProbeReference]::Hash($r)}
}
