param([ValidateSet('6502','z80')][string]$Machine='z80',[ValidatePattern('^[a-z0-9-]+$')][string]$Case='selected',[switch]$Frozen,[string[]]$MakeOptions=@(),[switch]$Scenarios,[switch]$NoCost,[switch]$CaptureSources,
      [string]$Root='output/tests/raycast-candidates',[ValidatePattern('^[a-z0-9-]+$')][string]$LogPrefix='raycast-candidate')
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
Push-Location $repo
function Read-BuildInputs {
    $paths=@(Get-ChildItem src/apps,src/platform/z80/app,src/platform/z80/common,src/platform/6502/app,src/platform/6502/common,src/include -Recurse -File | Where-Object {$_.Extension -in '.c','.h','.s','.asm','.inc'} | Select-Object -ExpandProperty FullName)
    $paths+=@((Get-Item makefile).FullName,(Get-Item scripts/build/build_raycast_engine.ps1).FullName,(Get-Item scripts/common/app_overlay_build.ps1).FullName)
    $paths | Sort-Object -Unique | ForEach-Object {[pscustomobject]@{file=$_.Substring($repo.Length+1).Replace('\','/');sha256=(Get-FileHash -LiteralPath $_ -Algorithm SHA256).Hash}}
}
try {
    $root=$Root;$snapshot="$root/$Case/$Machine"
    if(!$Frozen) {
        $build="$root/$Case-build";New-Item -ItemType Directory -Force "$build/$Machine" | Out-Null
        New-Item -ItemType Directory -Force $snapshot | Out-Null
        $before=@(Read-BuildInputs)
        $before | Export-Csv "$snapshot/build-inputs.csv" -NoTypeInformation
        if($CaptureSources) {
            foreach($item in $before) {
                $destination=Join-Path "$snapshot/source" $item.file
                New-Item -ItemType Directory -Force (Split-Path $destination -Parent) | Out-Null
                Copy-Item -LiteralPath $item.file -Destination $destination
            }
        }
        @($MakeOptions) | ConvertTo-Json | Set-Content "$snapshot/make-options.json"
        $previous=$ErrorActionPreference
        try {$ErrorActionPreference='Continue';make -o "system_$Machine" "app_${Machine}_RAYCAST" "app_${Machine}_RAYBENCH" "OUTDIR=$build" @MakeOptions *> "output/logs/$LogPrefix-$Case-build.log";$code=$LASTEXITCODE}
        finally {$ErrorActionPreference=$previous}
        if($code){throw "Build failed: $Case"}
        $after=@(Read-BuildInputs)
        if(($before | ConvertTo-Json -Compress) -cne ($after | ConvertTo-Json -Compress)){throw "Source changed during $Case build; discard and repeat this case"}
        foreach($program in @('RAYCAST','RAYBENCH')) {
            $programMap=Get-Content "$build/$Machine/$program.map" -Raw
            if($Machine -eq '6502') {
                $limit=[regex]::Match($programMap,'__RAM_LAST__\s+([0-9A-F]+)')
                if(!$limit.Success -or [Convert]::ToInt32($limit.Groups[1].Value,16) -gt 0x7D00){throw "$Case $program violates 6502 memory/512-byte stack gate"}
            } else {
                $limit=[regex]::Match($programMap,'__BSS_UNINITIALIZED_tail\s*= \$([0-9A-F]+)')
                if(!$limit.Success -or [Convert]::ToInt32($limit.Groups[1].Value,16) -gt 0x7E00 -or (Get-Item "$build/$Machine/$program.COM").Length -gt 19200){throw "$Case $program violates Z80 memory gate"}
            }
        }
        # C -D does not reach standalone .asm inputs. Verify that experiments
        # selecting conditional native paths actually linked those paths.
        $map=Get-Content "$build/$Machine/RAYCAST.map" -Raw
        if($Machine -eq 'z80') {
        foreach($probe in @(@('RAYCAST_Z80_CAST_LOCAL=on','cast_map'),@('RAYCAST_Z80_SEAM_SPLIT=on','fulljoint'),@('RAYCAST_Z80_PRODUCT_PAIR=on','noadd_pair'),@('RAYCAST_Z80_FRAME_RAYS=on','_rc_ray_ready'),@('RAYCAST_Z80_STREAM=outi','pair_full_outi'))) {
            if($MakeOptions -contains $probe[0] -and $map -notmatch ('(?m)^'+$probe[1]+'\s*=')){throw "Native selection missing: $($probe[0])"}
        }
        if($MakeOptions -contains 'RAYCAST_Z80_RECIP_TABLE=on' -and $MakeOptions -notcontains 'RAYCAST_Z80_ARITHMETIC=c' -and $map -notmatch '(?m)^small\s*=.*raycast_arithmetic_z80_asm'){throw 'Native reciprocal table selection missing'}
        if($MakeOptions -contains 'RAYCAST_Z80_SHAPE_PACK=on' -and $map -notmatch '(?m)^_rc_actor_delta\s*='){throw 'Packed actor table selection missing'}
        if($MakeOptions -contains 'RAYCAST_Z80_READY=native' -and $map -notmatch '(?m)^_rc_ray_ready\s*=.*raycast_ready_z80_asm'){throw 'Native ready adapter selection missing'}
        if($MakeOptions -contains 'RAYCAST_Z80_CLOCK=native' -and $map -notmatch '(?m)^_app_platform_vera_read_irq\s*=.*vera_irq_z80_asm'){throw 'Native IRQ transport selection missing'}
        if($MakeOptions -contains 'RAYCAST_Z80_COVERAGE=native' -and $map -notmatch '(?m)^_rc_coverage_build\s*=.*raycast_render_support_z80_asm'){throw 'Native actor coverage selection missing'}
        foreach($probe in @(@('RAYCAST_Z80_CAST_ARGS=stream','cast_args_stream'),@('RAYCAST_Z80_FOREGROUND_SKIP=on','paint'))) {
            if($MakeOptions -contains $probe[0] -and $map -notmatch ('(?m)^'+$probe[1]+'\s*=')){throw "Native selection missing: $($probe[0])"}
        }
        }
        New-Item -ItemType Directory -Force "$build/sd/$Machine/GAMES","$snapshot/raycast-build" | Out-Null
        Copy-Item output/sd/$Machine/* "$build/sd/$Machine" -Recurse -Force
        Copy-Item "$build/$Machine/RAYBENCH.COM" "$build/sd/$Machine/GAMES"
        & scripts/build/stage_raycast.ps1 -Machine $Machine -OutputRoot $build *> "output/logs/$LogPrefix-$Case-stage.log"
        foreach($file in @('RAYCAST.COM','RAYCAST.map','RAYBENCH.COM','RAYBENCH.map','RAYENG.OVL','RAYMENU.OVL')){Copy-Item "$build/$Machine/$file" $snapshot}
        Copy-Item "$build/$Machine/raycast-build/RAYENG.map" "$snapshot/raycast-build"
        Copy-Item "$build/emulator/images/$Machine/sdcard.img" $snapshot
    }
    # Separate object/executable paths allow a frozen benchmark and scene pass
    # for the same CPU/case to run together without overwriting a live runner.
    $probe=if($Scenarios){'scenes'}else{'bench'}
    $exe=Build-HostGuestHarness -Source tests/games/raycast/guest.c -Destination "$root/guest-$Machine-$Case-$probe.exe"
    if($Scenarios) {
        $env:JRE8BOS_RAYCAST_SCENARIOS=1
        foreach($mode in @('80','40','40R')) {
            if($mode -eq '40'){$env:JRE8BOS_RAYCAST_DETAIL40=1}
            if($mode -eq '40R'){$env:JRE8BOS_RAYCAST_RESPONSIVE=1}
            try {
                $log="output/logs/$LogPrefix-$Case-$mode-scenes.log"
                & $exe $Machine "output/rom/$Machine/rom_burn.bin" "$snapshot/sdcard.img" "$snapshot/RAYCAST.map" "$snapshot/frame" *> $log
                if($LASTEXITCODE){throw "Scene probe failed: $Case $mode"}
                Get-Content $log | Select-String '^TAIL'
            } finally {Remove-Item Env:JRE8BOS_RAYCAST_DETAIL40,Env:JRE8BOS_RAYCAST_RESPONSIVE -ErrorAction SilentlyContinue}
        }
    } else {
    $env:JRE8BOS_RAYCAST_BOARD_BENCH=1
    if($NoCost){Remove-Item Env:JRE8BOS_RAYCAST_BENCH_COST -ErrorAction SilentlyContinue}
    else {$env:JRE8BOS_RAYCAST_BENCH_COST=1}
    & $exe $Machine "output/rom/$Machine/rom_burn.bin" "$snapshot/sdcard.img" "$snapshot/RAYBENCH.map" "$snapshot/frame" *> "output/logs/$LogPrefix-$Case.log"
    if($LASTEXITCODE){throw "Benchmark failed: $Case"}
    Get-Content "output/logs/$LogPrefix-$Case.log" | Select-String '^BOARD|^BENCH STACK|^PASS'
    }
} finally {
    Remove-Item Env:JRE8BOS_RAYCAST_BOARD_BENCH,Env:JRE8BOS_RAYCAST_BENCH_COST,Env:JRE8BOS_RAYCAST_SCENARIOS -ErrorAction SilentlyContinue
    Pop-Location
}
