param([switch]$IncludePhysical)
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
Push-Location $repo
try {
    $root='output/tests/raycast-finish'
    foreach($cpu in @('6502','z80')) {
        foreach($map in @('RAYCAST.map','RAYBENCH.map','raycast-build/RAYENG.map')) {
            if((Get-FileHash "$root/accepted/$cpu/$map").Hash -ne (Get-FileHash "output/$cpu/$map").Hash) {throw "Promoted symbol map differs: $cpu/$map"}
        }
    }
    & (Join-Path $PSScriptRoot 'report_raycast_refine.ps1') -Root $root -LogPrefix raycast-finish -ReportBase RAYCAST_FINISH -AllowEngineChange -IncludePhysical:$IncludePhysical
    $memory=@();$cost=@();$streams=@()
    foreach($cpu in @('6502','z80')) {
        foreach($case in @('baseline','accepted')) {
            $dir="$root/$case/$cpu"
            foreach($app in @('RAYCAST','RAYBENCH')) {
                $map=Get-Content "$dir/$app.map" -Raw
                $pattern=if($cpu -eq '6502'){'__RAM_LAST__\s+([0-9A-F]+)'}else{'__BSS_UNINITIALIZED_tail\s*= \$([0-9A-F]+)'}
                $end=[Convert]::ToInt32([regex]::Match($map,$pattern).Groups[1].Value,16)
                $bytes=(Get-Item "$dir/$app.COM").Length
                $limit=if($cpu -eq '6502'){0x7D00}else{0x7E00}
                $memory+=[pscustomobject]@{cpu=$cpu;build=$case;artifact=$app;initialized_bytes=$bytes;ram_end_hex=$end.ToString('X4');ram_headroom=$limit-$end;image_headroom=$(if($cpu -eq 'z80'){19200-$bytes}else{''})}
            }
            foreach($app in @('RAYENG','RAYMENU')) {
                $bytes=[IO.File]::ReadAllBytes((Join-Path $repo "$dir/$app.OVL"))
                $end=[BitConverter]::ToUInt16($bytes,14)+[BitConverter]::ToUInt16($bytes,16)
                $memory+=[pscustomobject]@{cpu=$cpu;build=$case;artifact=$app;initialized_bytes=[BitConverter]::ToUInt16($bytes,10);ram_end_hex=$end.ToString('X4');ram_headroom=0x2600-$end;image_headroom=''}
            }
            $trial=-1
            foreach($line in Get-Content "output/logs/raycast-finish-$cpu-$case.log") {
                if($line -match '^BENCH_COST cpu=\S+ id=(\d+)') {$trial=[int]$Matches[1]}
                if($line -match '^COST cpu=\S+ kind=(\S+) cycles=(\d+)') {
                    $cost+=[pscustomobject]@{cpu=$cpu;build=$case;trial=$trial;kind=$Matches[1];cycles=[long]$Matches[2]}
                }
            }
            foreach($line in Get-Content "output/logs/raycast-finish-$cpu-$case-mixed30.log") {
                if($line -match '^STREAM cpu=\S+ rays=(\S+) steps=(\d+) release=(\d+) queue=(\d+) dropped=(\d+) reports=(\d+) hz=(\d+) mixed=(\d+)') {
                    if($Matches[3] -ne '1' -or $Matches[4] -ne '0' -or $Matches[5] -ne '0') {throw 'Invalid mixed input acceptance'}
                    $streams+=[pscustomobject]@{cpu=$cpu;build=$case;mode=$Matches[1];turns=[int]$Matches[2];release=[int]$Matches[3];queue=[int]$Matches[4];dropped=[int]$Matches[5];reports_per_device=[int]$Matches[6];hz_per_device=[int]$Matches[7];mixed=[int]$Matches[8]}
                }
            }
        }
    }
    if($streams.Count -ne 12) {throw 'Incomplete mixed-input matrix'}
    $memory | Export-Csv docs/games/RAYCAST_FINISH_MEMORY.csv -NoTypeInformation
    $cost | Export-Csv docs/games/RAYCAST_FINISH_COST.csv -NoTypeInformation
    $streams | Export-Csv docs/games/RAYCAST_FINISH_INPUT.csv -NoTypeInformation
} finally {Pop-Location}
