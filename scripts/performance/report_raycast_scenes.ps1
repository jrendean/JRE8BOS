param([switch]$Patterns,[switch]$WallPlans,[switch]$Packed)
if($Packed){$WallPlans=$true}
$tag=if($Packed){'wallpacked'}elseif($WallPlans){'wallplans'}elseif($Patterns){"raypatterns"}else{"raybench2"}
$planMarker=if($Packed){'^PLAN: bitmap 40 vs packed$'}else{'^PLAN: bitmap 40 vs absolute$'}
$sceneTag=if($Patterns -or $WallPlans){$tag}else{"rc-scenes"}
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
Push-Location $repo
try {
    $rows=foreach($machine in '6502','z80'){
        foreach($zone in 1..3){
            $lines=Get-Content "output/logs/$sceneTag-$machine-$zone.log"
            if($WallPlans -and !($lines -match $planMarker)){throw "Wrong wall diagnostic for $machine zone $zone"}
            if($Patterns) {
                $detail=$lines -match '^DETAIL '
                if(!$detail){throw "Missing detail comparison for $machine zone $zone"}
                Write-Host $detail
            }
            $measure=foreach($line in $lines){
                if($line -match '^SCENETILE cpu=(\w+) zone=(\d) scene=(\w+) id=(\d) cycles=(\d+) cells=(\d+)$'){
                    [pscustomobject]@{cpu=$Matches[1];zone=$matches[2];scene=$Matches[3];trial=$Matches[4];cycles=[int]$Matches[5];cells=[int]$Matches[6]}
                }
            }
            if($measure.Count -ne 16){throw "Invalid run on $machine Z$zone"}
            foreach($view in $measure|group scene){
                $g=$view.Group
                $base=($g[0].cycles+$g[3].cycles)/160000
                $tile=($g[1].cycles+$g[2].cycles)/160000
                if($WallPlans) {
                    [pscustomobject]@{cpu=$machine;zone=$zone;scene=$view.Name;bitmap_ms=[math]::Round($base,3);plan_ms=[math]::Round($tile,3);saved_pct=[math]::Round(100*(1-$tile/$base),2)}
                } else {
                    [pscustomobject]@{cpu=$machine;zone=$zone;scene=$view.Name;bitmap_ms=[math]::Round($base,3);tile_ms=[math]::Round($tile,3);saved_pct=[math]::Round(100*(1-$tile/$base),2);tile_coverage=[math]::Round(($g[1].cells+$g[2].cells)*100/11520,1)}
                }
            }
        }
    }
    $rows | Export-Csv "output/tests/$tag/scenes.csv" -NoTypeInformation
    $rows | Format-Table -AutoSize
} finally {Pop-Location}
