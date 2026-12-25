$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
Push-Location $repo
try {
    $root='output/tests/raycast-campaign'
    & (Join-Path $PSScriptRoot 'report_raycast_refine.ps1') -Root $root -LogPrefix raycast-campaign -ReportBase RAYCAST_CAMPAIGN -AllowEngineChange -AllowMenuChange
    $memory=@()
    foreach($cpu in @('6502','z80')) {
        foreach($case in @('baseline','accepted')) {
            $dir="$root/$case/$cpu"
            foreach($app in @('RAYCAST','RAYBENCH')) {
                $map=Get-Content "$dir/$app.map" -Raw
                $pattern=if($cpu -eq '6502'){'__RAM_LAST__\s+([0-9A-F]+)'}else{'__BSS_UNINITIALIZED_tail\s*= \$([0-9A-F]+)'}
                $match=[regex]::Match($map,$pattern)
                if(!$match.Success) {throw "Missing memory boundary $cpu/$app"}
                $end=[Convert]::ToInt32($match.Groups[1].Value,16)
                $bytes=(Get-Item "$dir/$app.COM").Length
                $limit=if($cpu -eq '6502'){0x7D00}else{0x7E00}
                if($end -gt $limit -or ($cpu -eq 'z80' -and $bytes -gt 19200)) {throw "Memory gate failed $cpu/$app"}
                $memory+=[pscustomobject]@{cpu=$cpu;build=$case;artifact=$app;initialized_bytes=$bytes;ram_end_hex=$end.ToString('X4');ram_headroom=$limit-$end}
            }
            foreach($app in @('RAYENG','RAYMENU')) {
                $bytes=[IO.File]::ReadAllBytes((Join-Path $repo "$dir/$app.OVL"))
                $end=[BitConverter]::ToUInt16($bytes,14)+[BitConverter]::ToUInt16($bytes,16)
                if($end -gt 0x2600) {throw "Overlay memory gate failed $cpu/$app"}
                $memory+=[pscustomobject]@{cpu=$cpu;build=$case;artifact=$app;initialized_bytes=[BitConverter]::ToUInt16($bytes,10);ram_end_hex=$end.ToString('X4');ram_headroom=0x2600-$end}
            }
        }
        foreach($map in @('RAYCAST.map','RAYBENCH.map','raycast-build/RAYENG.map')) {
            if((Get-FileHash "$root/accepted/$cpu/$map").Hash -ne (Get-FileHash "output/$cpu/$map").Hash) {throw "Promoted map differs $cpu/$map"}
        }
    }
    $memory | Export-Csv docs/games/RAYCAST_CAMPAIGN_MEMORY.csv -NoTypeInformation
} finally {Pop-Location}
