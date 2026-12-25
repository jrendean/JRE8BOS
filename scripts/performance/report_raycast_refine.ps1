param([switch]$IncludePhysical,[switch]$AllowEngineChange,[switch]$AllowMenuChange,
      [string]$Root='output/tests/raycast-refine',[string]$LogPrefix='raycast-refine',
      [ValidatePattern('^[A-Z0-9_]+$')][string]$ReportBase='RAYCAST_REFINEMENT')
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
Push-Location $repo
try {
    $root=$Root
    $timing=@();$scenes=@();$artifacts=@();$sources=@()
    foreach($cpu in @('6502','z80')) {
        foreach($case in @('baseline','accepted')) {
            $dir="$root/$case/$cpu"
            $log="output/logs/$LogPrefix-$cpu-$case.log"
            $lines=Get-Content $log
            if(!($lines -match '^PASS: board benchmark sequence')) {throw "Incomplete $log"}
            $rows=@(foreach($line in $lines) {
                if($line -match '^BOARD cpu=(\S+) id=(\d+) mode=(\S+) phase=(\S+) cycles=(\d+) frames=(\d+) steps=(\d+) video=(\d+) health=(\d+)') {
                    [pscustomobject]@{cpu=$cpu;build=$case;trial=[int]$Matches[2];mode=$Matches[3];phase=$Matches[4];cycles=[long]$Matches[5];pictures=[int]$Matches[6];steps=[int]$Matches[7];video=[int]$Matches[8];health=[int]$Matches[9];ms_per_picture_10MHz=[Math]::Round([long]$Matches[5]/10000/[int]$Matches[6],6);log=$log}
                }
            })
            if($rows.Count -ne 8) {throw "Missing trials $cpu/$case"}
            $timing+=$rows
            foreach($mode in @('80','40','40R')) {
                $sceneLog="output/logs/$LogPrefix-$cpu-$case-$mode-scenes.log"
                $tails=@(foreach($line in Get-Content $sceneLog) {
                    if($line -match '^TAIL cpu=(\S+) name=(\S+) samples=(\d+) max_cycles=(\d+)') {
                        [pscustomobject]@{cpu=$cpu;build=$case;mode=$mode;scene=$Matches[2];samples=[int]$Matches[3];max_cycles=[long]$Matches[4];log=$sceneLog}
                    }
                })
                if($tails.Count -ne 3) {throw "Incomplete scene results $sceneLog"}
                $scenes+=$tails
            }
            foreach($name in @('RAYCAST.COM','RAYCAST.map','RAYBENCH.COM','RAYBENCH.map','RAYENG.OVL','RAYMENU.OVL','raycast-build/RAYENG.map','sdcard.img','build-inputs.csv','make-options.json')) {
                $path="$dir/$name"
                # The runner emits no options file for an empty override list;
                # captured makefile defaults fully identify that selection.
                if($name -eq 'make-options.json' -and !(Test-Path $path)) {continue}
                $artifacts+=[pscustomobject]@{cpu=$cpu;build=$case;file=$path;bytes=(Get-Item $path).Length;sha256=(Get-FileHash $path).Hash}
            }
            foreach($item in Import-Csv "$dir/build-inputs.csv") {
                $captured="$dir/source/$($item.file)"
                if((Get-FileHash $captured).Hash -ne $item.sha256) {throw "Captured source changed $captured"}
                $sources+=[pscustomobject]@{cpu=$cpu;build=$case;file=$item.file;sha256=$item.sha256}
            }
        }
        foreach($name in @('RAYCAST.COM','RAYBENCH.COM','RAYENG.OVL','RAYMENU.OVL')) {
            $hash=(Get-FileHash "$root/accepted/$cpu/$name").Hash
            if((Get-FileHash "output/$cpu/$name").Hash -ne $hash -or (Get-FileHash "output/sd/$cpu/GAMES/$name").Hash -ne $hash) {throw "Staging mismatch $cpu/$name"}
        }
        foreach($module in @('RAYENG.OVL','RAYMENU.OVL')) {
            if($AllowEngineChange -and $module -eq 'RAYENG.OVL') {continue}
            if($AllowMenuChange -and $module -eq 'RAYMENU.OVL') {continue}
            if((Get-FileHash "$root/baseline/$cpu/$module").Hash -ne (Get-FileHash "$root/accepted/$cpu/$module").Hash) {throw "Overlay changed $cpu/$module"}
        }
        $viewport="$root/accepted/$cpu/viewport-start.bmp"
        $bytes=[IO.File]::ReadAllBytes((Join-Path $repo $viewport))
        $sha=[Security.Cryptography.SHA256]::Create()
        try {$hash=[BitConverter]::ToString($sha.ComputeHash($bytes,54+64*640*4,288*640*4)).Replace('-','')}
        finally {$sha.Dispose()}
        if($hash -ne '3D69486E93166C796E7DA240282FA6041B928412D950FFD91918B4B025EF5D1B') {throw "Viewport changed $cpu"}
        $artifacts+=[pscustomobject]@{cpu=$cpu;build='accepted';file=$viewport;bytes=$bytes.Length;sha256=(Get-FileHash $viewport).Hash}
    }
    $timing | Export-Csv "docs/games/${ReportBase}_TIMING.csv" -NoTypeInformation
    $scenes | Export-Csv "docs/games/${ReportBase}_SCENES.csv" -NoTypeInformation
    $artifacts | Export-Csv "docs/games/${ReportBase}_ARTIFACTS.csv" -NoTypeInformation
    $sources | Export-Csv "docs/games/${ReportBase}_SOURCES.csv" -NoTypeInformation
    if($IncludePhysical) {
        $physical=@(Import-Csv "$root/accepted-physical.csv")
        foreach($cpu in @('6502','z80')) {
            $rows=@($physical | Where-Object cpu -eq $cpu)
            if($rows.Count -ne 8) {throw "Incomplete physical comparison $cpu"}
            foreach($row in $rows) {
                if($row.run_complete -ne 'True' -or [int]$row.steps -ne 32 -or [int]$row.dropped) {throw "Invalid physical result $cpu"}
            }
            $transcript=Get-Content "$root/accepted-$cpu-physical.txt" -Raw
            if($transcript -notmatch 'RAYBENCH: complete' -or $transcript -notmatch 'A:\\>\s*$') {throw "Missing physical console return $cpu"}
        }
        $physical | Export-Csv "docs/games/${ReportBase}_PHYSICAL.csv" -NoTypeInformation
    }
    $timing | Where-Object phase -eq render | Group-Object cpu,build,mode | ForEach-Object {
        '{0}: {1:N6} ms' -f $_.Name,(($_.Group | Measure-Object ms_per_picture_10MHz -Average).Average)
    }
} finally {Pop-Location}
