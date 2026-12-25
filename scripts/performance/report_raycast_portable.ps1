param([switch]$IncludePhysical)
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
Push-Location $repo
try {
    $root='output/tests/raycast-portable'
    $timing=@();$artifacts=@();$scenes=@();$sources=@();$cost=@();$rejected=@()
    foreach($cpu in @('6502','z80')) {
        foreach($name in @('RAYCAST.COM','RAYBENCH.COM','RAYENG.OVL','RAYMENU.OVL')) {
            $hash=(Get-FileHash "$root/accepted/$cpu/$name").Hash
            if((Get-FileHash "output/$cpu/$name").Hash -ne $hash -or (Get-FileHash "output/sd/$cpu/GAMES/$name").Hash -ne $hash){throw "Selected/staged mismatch $cpu/$name"}
        }
        $cases=if($cpu -eq '6502'){@('baseline','style','irq-half','packet','combined','frame-color','height-four','memo-two','selected','math','accepted')}else{@('baseline','style','final','packet-final','selected','wide','math','accepted')}
        foreach($case in $cases) {
            $log=if($cpu -eq 'z80' -and $case -eq 'baseline'){'output/logs/raycast-z80-pairs-baseline.log'}else{"output/logs/raycast-portable-$cpu-$case.log"}
            $lines=Get-Content $log
            if(!($lines -match '^PASS: board benchmark sequence')){throw "Incomplete acceptance log $log"}
            $rows=@(foreach($line in $lines) {
                if($line -match '^BOARD cpu=(\S+) id=(\d+) mode=(\S+) phase=(\S+) cycles=(\d+) frames=(\d+) steps=(\d+) video=(\d+) health=(\d+)') {
                    [pscustomobject]@{cpu=$Matches[1];build=$case;trial=[int]$Matches[2];mode=$Matches[3];phase=$Matches[4];cycles=[long]$Matches[5];frames=[int]$Matches[6];steps=[int]$Matches[7];video=[int]$Matches[8];health=[int]$Matches[9];ms_per_picture_10MHz=[Math]::Round([long]$Matches[5]/10000/[int]$Matches[6],6);log=$log}
                }
            })
            if($rows.Count -ne 8){throw "Incomplete timing trials $cpu/$case"}
            $timing+=$rows
            $dir="$root/$case/$cpu"
            foreach($name in @('RAYCAST.COM','RAYCAST.map','RAYBENCH.COM','RAYBENCH.map','RAYENG.OVL','RAYMENU.OVL','raycast-build/RAYENG.map','sdcard.img','build-inputs.csv','make-options.json')) {
                $path="$dir/$name"
                if(Test-Path $path){$artifacts+=[pscustomobject]@{cpu=$cpu;build=$case;file=$path;bytes=(Get-Item $path).Length;sha256=(Get-FileHash $path).Hash}}
            }
        }
        foreach($case in @('baseline','accepted')) {
            foreach($mode in @('80','40','40R')) {
                $log=if($cpu -eq 'z80' -and $case -eq 'baseline'){"output/logs/raycast-z80-setup-combined-$mode-scenes.log"}else{"output/logs/raycast-portable-$cpu-$case-$mode-scenes.log"}
                $rows=@(foreach($line in Get-Content $log) {
                    if($line -match '^TAIL cpu=(\S+) name=(\S+) samples=(\d+) max_cycles=(\d+)') {
                        [pscustomobject]@{cpu=$Matches[1];build=$case;mode=$mode;scene=$Matches[2];samples=[int]$Matches[3];max_cycles=[long]$Matches[4];ms_10MHz=[long]$Matches[4]/10000;log=$log}
                    }
                })
                if($rows.Count -ne 3){throw "Incomplete scenes $cpu/$case/$mode"}
                $scenes+=$rows
            }
            $log=if($cpu -eq 'z80' -and $case -eq 'baseline'){'output/logs/raycast-z80-pairs-baseline.log'}else{"output/logs/raycast-portable-$cpu-$case.log"}
            $trial=-1;$count=0
            foreach($line in Get-Content $log) {
                if($line -match '^BENCH_COST cpu=\S+ id=(\d+)') {
                    if($trial -ge 0 -and [int]$Matches[1] -eq 0){break} # subsequent cancellation check
                    $trial=[int]$Matches[1]
                }
                if($line -match '^COST cpu=(\S+) kind=(\S+) cycles=(\d+)') {
                    $cost+=[pscustomobject]@{cpu=$Matches[1];build=$case;trial=$trial;kind=$Matches[2];cycles=[long]$Matches[3];log=$log};++$count
                }
            }
            if($count -ne 128){throw "Incomplete costs $cpu/$case"}
        }
        # Source IDs refer to the captured build, never freshly substituted
        # working-tree files. This keeps historical evidence reproducible.
        foreach($item in Import-Csv "$root/accepted/$cpu/build-inputs.csv") {
            $capture="$root/accepted/$cpu/source/$($item.file)"
            if((Get-FileHash $capture).Hash -ne $item.sha256){throw "Captured source changed $capture"}
            $sources+=[pscustomobject]@{cpu=$cpu;build='accepted';file=$item.file;sha256=$item.sha256;capture=$capture}
        }
    }
    foreach($case in @('pair-limit','eight-limit')) {
        $dir="$root/$case-build/6502";$text=Get-Content "$dir/RAYCAST.map" -Raw
        $end=[Convert]::ToInt32([regex]::Match($text,'__RAM_LAST__\s+([0-9A-F]+)').Groups[1].Value,16)
        if($end -le 0x7D00){throw "Rejection no longer explains memory gate: $case"}
        $rejected+=[pscustomobject]@{cpu='6502';build=$case;reason='512-byte stack reserve would be violated';ram_end_hex=$end.ToString('X4');excess_bytes=$end-0x7D00;image_bytes=(Get-Item "$dir/RAYCAST.COM").Length;sha256=(Get-FileHash "$dir/RAYCAST.COM").Hash;map="$dir/RAYCAST.map"}
    }
    $timing | Export-Csv docs/games/RAYCAST_PORTABLE_TIMING.csv -NoTypeInformation
    $scenes | Export-Csv docs/games/RAYCAST_PORTABLE_SCENES.csv -NoTypeInformation
    $cost | Export-Csv docs/games/RAYCAST_PORTABLE_COST.csv -NoTypeInformation
    $artifacts | Export-Csv docs/games/RAYCAST_PORTABLE_ARTIFACTS.csv -NoTypeInformation
    $sources | Export-Csv docs/games/RAYCAST_PORTABLE_SOURCES.csv -NoTypeInformation
    $rejected | Export-Csv docs/games/RAYCAST_PORTABLE_REJECTED.csv -NoTypeInformation
    if($IncludePhysical) {
        $rows=@(Import-Csv "$root/accepted-physical.csv")
        foreach($cpu in @('6502','z80')) {
            $cpuRows=@($rows | Where-Object cpu -eq $cpu)
            if($cpuRows.Count -ne 8){throw "Incomplete physical comparison $cpu"}
            foreach($row in $cpuRows){if($row.run_complete -ne 'True' -or [int]$row.steps -ne 32 -or [int]$row.dropped){throw 'Invalid physical acceptance'}}
        }
        $rows | Export-Csv docs/games/RAYCAST_PORTABLE_PHYSICAL.csv -NoTypeInformation
    }
    Write-Output 'PASS: selected/staged artifacts, captured source IDs, controls, scenes, costs and rejected memory experiments'
} finally {Pop-Location}
