param([switch]$IncludePhysical)
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
Push-Location $repo
try {
    $root='output/tests/raycast-z80-dispatch'
    foreach($name in @('RAYCAST.COM','RAYBENCH.COM','RAYENG.OVL','RAYMENU.OVL')) {
        if((Get-FileHash "output/z80/$name").Hash -ne (Get-FileHash "$root/final/z80/$name").Hash){throw "Selected artifact differs: $name"}
        if((Get-FileHash "output/sd/z80/GAMES/$name").Hash -ne (Get-FileHash "output/z80/$name").Hash){throw "Staged artifact differs: $name"}
    }
    $timing=@();$artifacts=@();$scenes=@()
    foreach($case in @('baseline','clock-c','clock-native','ready','combined','stream','batch','ready-sp','final')) {
        $log=if($case -eq 'baseline'){'output/logs/raycast-z80-tight-batch.log'}else{"output/logs/raycast-z80-dispatch-$case.log"}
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
    foreach($case in @('baseline','final')) {
        foreach($mode in @('80','40','40R')) {
            $log=if($case -eq 'baseline'){"output/logs/raycast-z80-tight-batch-$mode-scenes.log"}else{"output/logs/raycast-z80-dispatch-final-$mode-scenes.log"}
            foreach($line in Get-Content $log) {
                if($line -match '^TAIL cpu=z80 name=(\S+) samples=(\d+) max_cycles=(\d+)') {
                    $scenes+=[pscustomobject]@{build=$case;mode=$mode;scene=$Matches[1];samples=$Matches[2];max_cycles=[long]$Matches[3];ms_10MHz=[long]$Matches[3]/10000;log=$log}
                }
            }
        }
    }
    if($scenes.Count -ne 18){throw 'Incomplete scenes'}
    $timing | Export-Csv docs/games/RAYCAST_Z80_DISPATCH_TIMING.csv -NoTypeInformation
    $artifacts | Export-Csv docs/games/RAYCAST_Z80_DISPATCH_ARTIFACTS.csv -NoTypeInformation
    $scenes | Export-Csv docs/games/RAYCAST_Z80_DISPATCH_SCENES.csv -NoTypeInformation
    $paths=@('src/apps/common/app_platform_vera.h','src/apps/common/app_platform_vera.c','src/apps/common/app_platform_vera_irq.c','src/platform/z80/common/vera_irq_z80.asm','src/apps/games/raycast/control.c','src/platform/z80/app/raycast_ready_z80.asm','src/platform/z80/app/raycast_columns_z80.asm','src/apps/games/raycast/columns.h','tests/games/raycast/irq_probe.c','tests/games/raycast/transfer.inc','scripts/test/test_raycast_native.ps1','tests/games/raycast/guest.c','src/apps/games/raycast/raycast.c','src/apps/games/raycast/actor_shape_tables.c','src/apps/games/raycast/rays.h','src/apps/games/raycast/ray_cached_z80.c','src/platform/z80/app/raycast_ray_z80.asm','src/platform/z80/app/raycast_fill_z80.asm','src/platform/z80/app/raycast_columns_z80.asm','scripts/build/generate_raycast_shapes.ps1','tests/games/raycast/shapes_test.c','tests/games/raycast/ray_product_test.c','tests/games/raycast/ray_product_probe_z80.asm','tests/games/raycast/frame_rays_test.c','tests/games/raycast/cost.inc','src/apps/games/raycast/arithmetic.c','src/apps/games/raycast/reciprocal_table.c','src/platform/z80/app/raycast_arithmetic_z80.asm','src/platform/z80/app/raycast_cast_z80.asm','scripts/build/generate_raycast_reciprocal.ps1','scripts/test/test_portable_fixture.ps1','makefile','scripts/build/build_raycast_engine.ps1','src/apps/games/raycast/geometry.c','src/apps/games/raycast/engine.c','src/platform/z80/app/raycast_ratio_z80.asm','src/platform/z80/app/raycast_column_buffer_z80.asm','src/platform/z80/app/raycast_fill_z80.asm','src/platform/z80/app/raycast_wall_z80.asm','src/platform/z80/app/raycast_foreground_z80.asm','tests/games/raycast/ratio_test.c','tests/games/raycast/ratio_reference.c','tests/games/raycast/fill_test.c','tests/games/raycast/fill_probe_z80.asm','scripts/test/test_raycast.ps1','scripts/performance/profile_raycast_z80_next.ps1')
    $paths | Sort-Object -Unique | ForEach-Object {[pscustomobject]@{file=$_;sha256=(Get-FileHash $_ -Algorithm SHA256).Hash}} | Export-Csv docs/games/RAYCAST_Z80_DISPATCH_SOURCES.csv -NoTypeInformation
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
        $physical | Export-Csv docs/games/RAYCAST_Z80_DISPATCH_PHYSICAL.csv -NoTypeInformation
    }
    Write-Output 'PASS: selected/staged identities and batch evidence'
} finally {Pop-Location}
