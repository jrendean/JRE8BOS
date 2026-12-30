param([switch]$Packed)
$tag=if($Packed){'wallpacked'}else{'wallplans'}
$planMarker=if($Packed){'^PLAN: bitmap 40 vs packed$'}else{'^PLAN: bitmap 40 vs absolute$'}
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
Push-Location $repo
try {
    $rows=foreach($machine in '6502','z80'){
        foreach($zone in 1..3){
            $lines=Get-Content "output/logs/$tag-$machine-$zone.log"
            if(!($lines -match $planMarker)){throw "Wrong wall diagnostic for $machine zone $zone"}
            $measure=foreach($line in $lines){
                if($line -match '^SCENEPLAN cpu=(\w+) zone=(\d) scene=(\w+) id=(\d) cycles=(\d+)$'){
                    [pscustomobject]@{cpu=$Matches[1];zone=$matches[2];scene=$Matches[3];trial=$Matches[4];cycles=[int]$Matches[5]}
                }
            }
            if($measure.Count -ne 16){throw "Invalid run on $machine Z$zone"}
            foreach($view in $measure|group scene){
                $g=$view.Group
                $base=($g[0].cycles+$g[3].cycles)/160000
                $plan=($g[1].cycles+$g[2].cycles)/160000
                [pscustomobject]@{cpu=$machine;zone=$zone;scene=$view.Name;bitmap_ms=[math]::Round($base,3);plan_ms=[math]::Round($plan,3);saved_pct=[math]::Round(100*(1-$plan/$base),2)}
            }
        }
    }
    $rows | Export-Csv "output/tests/$tag/scenes.csv" -NoTypeInformation
    $rows | Format-Table -AutoSize
} finally {Pop-Location}
