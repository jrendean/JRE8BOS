param([switch]$IncludePhysical)
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
Push-Location $repo
try {
    $root='output/tests/raycast-z80-rows'
    foreach($name in @('RAYCAST.COM','RAYBENCH.COM','RAYENG.OVL','RAYMENU.OVL')) {
        if((Get-FileHash "output/z80/$name").Hash -ne (Get-FileHash "$root/selected/z80/$name").Hash){throw "Selected artifact differs: $name"}
        if((Get-FileHash "output/sd/z80/GAMES/$name").Hash -ne (Get-FileHash "output/z80/$name").Hash){throw "Staged artifact differs: $name"}
    }
    $timing=@();$artifacts=@();$scenes=@()
    foreach($case in @('baseline','shapes','combined','rows-shared','limit112','limit80','live-shapes','selected')) {
        $log=if($case -eq 'baseline'){'output/logs/raycast-z80-core-combined-active.log'}else{"output/logs/raycast-z80-rows-$case.log"}
        $rows=@(foreach($line in Get-Content $log) {
            if($line -match '^BOARD cpu=z80 id=(\d+) mode=(\S+) phase=(\S+) cycles=(\d+) frames=(\d+) steps=(\d+) video=(\d+) health=(\d+)') {
                [pscustomobject]@{build=$case;trial=$Matches[1];mode=$Matches[2];phase=$Matches[3];cycles=[long]$Matches[4];frames=[int]$Matches[5];steps=$Matches[6];video=$Matches[7];health=$Matches[8];ms_per_frame_10MHz=[Math]::Round(([long]$Matches[4]/10000/[int]$Matches[5]),3);log=$log}
            }
        })
        if($rows.Count -ne 8){throw "Incomplete benchmark: $case"}
        $timing+=$rows
        $d="$root/$case/z80"
        foreach($name in @('RAYCAST.COM','RAYCAST.map','RAYBENCH.COM','RAYBENCH.map','RAYENG.OVL','RAYMENU.OVL','raycast-build/RAYENG.map','sdcard.img')) {
            $path="$d/$name"
            $artifacts+=[pscustomobject]@{build=$case;file=$path;bytes=(Get-Item $path).Length;sha256=(Get-FileHash $path -Algorithm SHA256).Hash}
        }
    }
    foreach($case in @('baseline','shapes','limit80','selected')) {
        foreach($mode in @('80','40','40R')) {
            $log=if($case -eq 'baseline'){"output/logs/raycast-z80-core-combined-active-$mode-scenes.log"}else{"output/logs/raycast-z80-rows-$case-$mode-scenes.log"}
            foreach($line in Get-Content $log) {
                if($line -match '^TAIL cpu=z80 name=(\S+) samples=(\d+) max_cycles=(\d+)') {
                    $scenes+=[pscustomobject]@{build=$case;mode=$mode;scene=$Matches[1];samples=$Matches[2];max_cycles=[long]$Matches[3];ms_10MHz=[long]$Matches[3]/10000;log=$log}
                }
            }
        }
    }
    if($scenes.Count -ne 36){throw 'Incomplete scenes'}
    $rejected=@()
    foreach($line in Get-Content output/logs/raycast-z80-rows-c-diagnostic.log) {
        if($line -match '^BENCH_REJECT id=(\d+) expected=(\d+) frames=(\d+) steps=(\d+) drops=(\d+) cycles=(\d+)') {
            $rejected+=[pscustomobject]@{build='rows-c';trial=$Matches[1];frames=$Matches[3];steps=$Matches[4];dropped=$Matches[5];cycles=$Matches[6];reason='Failed benchmark zero-drop contract';log='output/logs/raycast-z80-rows-c-diagnostic.log'}
        }
    }
    if($rejected.Count -ne 1){throw 'Missing rejected C overload evidence'}
    $rejected | Export-Csv docs/games/RAYCAST_Z80_ROWS_REJECTED.csv -NoTypeInformation
    $transport=@()
    foreach($kind in @('reference','shared')) {foreach($mode in @('full','half')) {
        $log="output/logs/raycast-z80-rows-$kind-$mode.log"
        foreach($line in Get-Content $log) {
            if($line -match '^PASS: z80 paired columns half=(\d+) writes=(\d+),.*cycles=(\d+)') {
                $transport+=[pscustomobject]@{implementation=$kind;half=$Matches[1];writes=$Matches[2];cycles=$Matches[3];log=$log}
            }
        }
    }}
    if($transport.Count -ne 4){throw 'Incomplete transport evidence'}
    $transport | Export-Csv docs/games/RAYCAST_Z80_ROWS_TRANSPORT.csv -NoTypeInformation
    $equivalence=@()
    foreach($log in @('output/logs/raycast-z80-rows-selected.log','output/logs/raycast-z80-rows-selected-guest.log','output/logs/raycast-z80-rows-selected-80-scenes.log','output/logs/raycast-z80-rows-selected-40-scenes.log','output/logs/raycast-z80-rows-selected-40R-scenes.log')) {
        foreach($line in Get-Content $log) {
            if($line -match '^COLUMN_EQUIV cpu=z80 checked=(\d+)') {
                $equivalence+=[pscustomobject]@{checked_columns=$Matches[1];log=$log}
            }
        }
    }
    if($equivalence.Count -ne 5){throw 'Incomplete whole-column equivalence evidence'}
    $equivalence | Export-Csv docs/games/RAYCAST_Z80_ROWS_EQUIVALENCE.csv -NoTypeInformation
    $timing | Export-Csv docs/games/RAYCAST_Z80_ROWS_TIMING.csv -NoTypeInformation
    $artifacts | Export-Csv docs/games/RAYCAST_Z80_ROWS_ARTIFACTS.csv -NoTypeInformation
    $scenes | Export-Csv docs/games/RAYCAST_Z80_ROWS_SCENES.csv -NoTypeInformation
    $paths=@('src/apps/games/raycast/actor_shape_tables.c','src/apps/games/raycast/column_rows.c','src/apps/games/raycast/columns.c','src/apps/games/raycast/columns.h','src/apps/games/raycast/raycast.c','src/platform/z80/app/raycast_columns_z80.asm','scripts/build/generate_raycast_shapes.ps1','tests/games/raycast/shapes_test.c','tests/games/raycast/columns_probe.c','tests/games/raycast/guest.c','tests/games/raycast/transfer.inc','scripts/test/test_raycast_native.ps1','src/apps/games/raycast/arithmetic.c','src/apps/games/raycast/reciprocal_table.c','src/platform/z80/app/raycast_arithmetic_z80.asm','src/platform/z80/app/raycast_cast_z80.asm','scripts/build/generate_raycast_reciprocal.ps1','scripts/test/test_portable_fixture.ps1','makefile','scripts/build/build_raycast_engine.ps1','src/apps/games/raycast/geometry.c','src/apps/games/raycast/engine.c','src/platform/z80/app/raycast_ratio_z80.asm','src/platform/z80/app/raycast_column_buffer_z80.asm','src/platform/z80/app/raycast_fill_z80.asm','src/platform/z80/app/raycast_wall_z80.asm','src/platform/z80/app/raycast_foreground_z80.asm','tests/games/raycast/ratio_test.c','tests/games/raycast/ratio_reference.c','tests/games/raycast/fill_test.c','tests/games/raycast/fill_probe_z80.asm','scripts/test/test_raycast.ps1','scripts/performance/profile_raycast_z80_next.ps1')
    $paths | ForEach-Object {[pscustomobject]@{file=$_;sha256=(Get-FileHash $_ -Algorithm SHA256).Hash}} | Export-Csv docs/games/RAYCAST_Z80_ROWS_SOURCES.csv -NoTypeInformation
    if($IncludePhysical) {
        $physical=@()
        foreach($case in @('baseline','selected')) {
            $path=if($case -eq 'baseline'){"$root/baseline/physical.csv"}else{"$root/selected-physical.csv"}
            $rows=@(Import-Csv $path | Where-Object {$_.cpu -eq 'z80'})
            if($rows.Count -ne 8){throw "Incomplete physical run: $case"}
            for($i=0;$i -lt 8;++$i) {
                $row=$rows[$i]
                if([int]$row.trial -ne $i -or $row.run_complete -ne 'True' -or [int]$row.steps -ne 32 -or [int]$row.dropped -ne 0){throw "Invalid physical trial: $case $i"}
                $physical+=$row | Select-Object @{n='build';e={$case}},*,@{n='evidence';e={$path}}
            }
        }
        $physical | Export-Csv docs/games/RAYCAST_Z80_ROWS_PHYSICAL.csv -NoTypeInformation
    }
    Write-Output 'PASS: selected/staged identities and batch evidence'
} finally {Pop-Location}
