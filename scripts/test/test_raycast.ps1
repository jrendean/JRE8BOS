param([switch]$Guest,[switch]$GuestOnly,[switch]$Faults,[ValidateSet('6502','z80')][string[]]$Machine=@('6502','z80'))
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
Push-Location $repo
try {
    if(!$GuestOnly) {
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-campaign -Definitions RC_CELL_BYTES -Sources @('tests/games/raycast/campaign_test.c','src/apps/games/raycast/model.c','src/apps/games/raycast/game.c') -SymbolPrefix campaign_test -Z80Define CAMPAIGN_Z80_TEST -MaxCycles 2000000000
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-control -Definitions @('RC_LATE_ACTIONS','RC_INPUT_FILTER') -Sources @('tests/games/raycast/control_test.c','src/apps/common/app_input_state.c','src/apps/common/app_input_actions.c') -SymbolPrefix control_test -Z80Define CONTROL_Z80_TEST
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-foreground-cache -Definitions @('RC_FOREGROUND_COVERAGE','RC_COVERAGE_NATIVE','RC_WALL_CACHE') -AssemblerDefinitions6502 RC_WALL_CACHE -Z80AssemblerDefinitions @('RC_FOREGROUND_SKIP','RC_COVERAGE_NATIVE','RC_WALL_CACHE') -Sources @('tests/games/raycast/foreground_test.c','tests/games/raycast/foreground_reference.c','src/apps/games/raycast/render_mode.c','src/apps/games/raycast/foreground_coverage.c') -Sources6502 @('src/platform/6502/app/raycast_foreground_6502.s','src/platform/6502/app/raycast_even_fill_6502.s') -SourcesZ80 @('src/platform/z80/app/raycast_foreground_z80.asm','src/platform/z80/app/raycast_render_support_z80.asm','src/platform/z80/app/raycast_fill_z80.asm') -SymbolPrefix fg_test -Z80Define FG_Z80_TEST -MaxCycles 2000000000
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-material-colors -Definitions RC_WALL_COLOR_TABLE -Sources @('tests/games/raycast/color_test.c','src/apps/games/raycast/render_mode.c') -SymbolPrefix color_test -Z80Define COLOR_Z80_TEST
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-wall-key -Definitions @('WALL_TEST_STYLE_KEY','RC_SEAM_SPLIT') -Z80AssemblerDefinitions RC_SEAM_SPLIT -Sources @('tests/games/raycast/wall_test.c','tests/games/raycast/wall_reference.c','src/apps/games/raycast/render_mode.c') -Sources6502 @('src/platform/6502/app/raycast_wall_6502.s','src/platform/6502/app/raycast_even_fill_6502.s') -SourcesZ80 @('src/platform/z80/app/raycast_wall_z80.asm','src/platform/z80/app/raycast_fill_z80.asm') -SymbolPrefix wall_test -Z80Define WALL_Z80_TEST -MaxCycles 2000000000
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-shapes -Sources @('tests/games/raycast/shapes_test.c','src/apps/games/raycast/actor_shape_tables.c') -SymbolPrefix shapes_test -Z80Define SHAPES_Z80_TEST
    $modelSources=@('tests/games/raycast/model_test.c','tests/games/raycast/ray_reference.c','src/apps/games/raycast/model.c','src/apps/games/raycast/geometry.c','src/apps/games/raycast/game.c')
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-shapes-packed -Definitions RC_ACTOR_PACK -Sources @('tests/games/raycast/shapes_test.c','src/apps/games/raycast/actor_shape_tables.c') -SymbolPrefix shapes_test -Z80Define SHAPES_Z80_TEST
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-ray-product -Definitions RC_PRODUCT_6502_TEST -AssemblerDefinitions6502 @('RC_RAY_PRODUCT_PAIR_6502','RC_RAY_ZERO_6502') -Sources6502 @('tests/games/raycast/ray_product_probe_6502.s','src/platform/6502/app/raycast_ray_6502.s') -Z80AssemblerDefinitions RC_RAY_PRODUCT_PAIR -Sources @('tests/games/raycast/ray_product_test.c') -SourcesZ80 @('tests/games/raycast/ray_product_probe_z80.asm','src/platform/z80/app/raycast_ray_z80.asm') -SymbolPrefix product_test -Z80Define PRODUCT_Z80_TEST -MaxCycles 500000000
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-native-sine -AssemblerDefinitions6502 RC_SINE_NATIVE -Z80AssemblerDefinitions RC_SINE_NATIVE -Sources tests/games/raycast/sine_test.c -Sources6502 src/platform/6502/app/raycast_project_6502.s -SourcesZ80 src/platform/z80/app/raycast_project_z80.asm -SymbolPrefix sine_test -Z80Define SINE_Z80_TEST
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-cell-bytes -Definitions RC_CELL_BYTES -Sources @('tests/games/raycast/visibility_test.c','tests/games/raycast/visibility_reference.c','src/apps/games/raycast/model.c') -SymbolPrefix visibility_test -Z80Define VISIBILITY_Z80_TEST -MaxCycles 2000000000
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-fast-math -Sources tests/games/raycast/fast_math_test.c -AssemblerDefinitions6502 RC_FRACTION_FAST_6502 -Sources6502 @('tests/games/raycast/fraction_probe_6502.s','src/platform/6502/app/raycast_cast_6502.s') -SourcesZ80 @('tests/games/raycast/fraction_probe_z80.asm','src/platform/z80/app/raycast_cast_z80.asm') -SymbolPrefix fast_test -Z80Define FAST_Z80_TEST -MaxCycles 2000000000
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-cache-leaf -Definitions @('RC_WALL_CACHE','RC_WALL_CACHE_LEAF','RC_SEAM_SPLIT') -AssemblerDefinitions6502 RC_WALL_CACHE_NATIVE -Z80AssemblerDefinitions @('RC_WALL_CACHE_NATIVE','RC_SEAM_SPLIT') -Sources @('tests/games/raycast/wall_cache_test.c','tests/games/raycast/wall_reference.c','src/apps/games/raycast/render_mode.c') -Sources6502 @('src/platform/6502/app/raycast_wall_6502.s','src/platform/6502/app/raycast_even_fill_6502.s') -SourcesZ80 @('src/platform/z80/app/raycast_wall_z80.asm','src/platform/z80/app/raycast_fill_z80.asm') -SymbolPrefix cache_test -Z80Define CACHE_Z80_TEST -MaxCycles 2000000000
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-cache-c -Definitions @('RC_WALL_CACHE','RC_WALL_CACHE_LEAF') -Sources @('tests/games/raycast/wall_cache_test.c','tests/games/raycast/wall_reference.c','src/apps/games/raycast/wall_cache.c','src/apps/games/raycast/wall.c','src/apps/games/raycast/render_mode.c') -SymbolPrefix cache_test -Z80Define CACHE_Z80_TEST -MaxCycles 2000000000
    & (Join-Path $PSScriptRoot 'test_raycast_frame_math.ps1')
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-fill -Sources @('tests/games/raycast/fill_test.c') -SourcesZ80 @('tests/games/raycast/fill_probe_z80.asm','src/platform/z80/app/raycast_fill_z80.asm') -SymbolPrefix fill_test -Z80Define FILL_Z80_TEST -MaxCycles 2000000000
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-coverage-native -Z80AssemblerDefinitions RC_COVERAGE_NATIVE -Definitions @('RC_FOREGROUND_COVERAGE','RC_COVERAGE_NATIVE') -Sources @('tests/games/raycast/coverage_test.c','src/apps/games/raycast/foreground_coverage.c') -SourcesZ80 src/platform/z80/app/raycast_render_support_z80.asm -SymbolPrefix coverage_test -Z80Define COVERAGE_Z80_TEST -MaxCycles 2000000000
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-order-native -Z80AssemblerDefinitions RC_ORDER_NATIVE_Z80 -Definitions RC_ORDER_NATIVE_Z80 -Sources @('tests/games/raycast/order_test.c','src/apps/games/raycast/render_order.c') -SourcesZ80 src/platform/z80/app/raycast_render_support_z80.asm -SymbolPrefix order_test -Z80Define ORDER_Z80_TEST
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-pair-tag -Definitions @('RC_FOREGROUND_COVERAGE','RC_COVERAGE_NATIVE','RC_PAIR_TAG_TEST','RC_WALL_PAIR_OVERPAINT') -Z80AssemblerDefinitions @('RC_WALL_PAIR_OVERPAINT','RC_WALL_PAIR_LEAF','RC_COVERAGE_NATIVE') -Sources @('tests/games/raycast/coverage_test.c','src/apps/games/raycast/foreground_coverage.c') -Sources6502 src/apps/games/raycast/wall_pair.c -SourcesZ80 @('src/platform/z80/app/raycast_render_support_z80.asm','src/platform/z80/app/raycast_render_support_z80.asm') -SymbolPrefix coverage_test -Z80Define COVERAGE_Z80_TEST -MaxCycles 2000000000
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-foreground-skip -Definitions @('RC_FOREGROUND_COVERAGE','RC_COVERAGE_NATIVE') -Z80AssemblerDefinitions @('RC_FOREGROUND_SKIP','RC_COVERAGE_NATIVE') -Sources @('tests/games/raycast/foreground_test.c','tests/games/raycast/foreground_reference.c','src/apps/games/raycast/render_mode.c','src/apps/games/raycast/foreground_coverage.c') -Sources6502 @('src/platform/6502/app/raycast_foreground_6502.s','src/platform/6502/app/raycast_even_fill_6502.s') -SourcesZ80 @('src/platform/z80/app/raycast_foreground_z80.asm','src/platform/z80/app/raycast_render_support_z80.asm','src/platform/z80/app/raycast_fill_z80.asm') -SymbolPrefix fg_test -Z80Define FG_Z80_TEST -MaxCycles 2000000000
    foreach($part in 0,1) {
        & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name "raycast-ratio-$part" -Definitions "RATIO_PART=$part" -Sources @('tests/games/raycast/ratio_test.c','tests/games/raycast/ratio_reference.c') -SourcesZ80 @('src/platform/z80/app/raycast_ratio_z80.asm') -SymbolPrefix ratio_test -Z80Define RATIO_Z80_TEST -MaxCycles 2000000000
    }
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-order -Definitions RC_ORDER_NATIVE_6502 -Sources @('tests/games/raycast/order_test.c','src/apps/games/raycast/render_order.c') -Sources6502 @('src/platform/6502/app/raycast_order_6502.s') -SymbolPrefix order_test -Z80Define ORDER_Z80_TEST
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-project -Definitions RC_PROJECT_NATIVE -Sources @('tests/games/raycast/project_test.c','src/apps/games/raycast/model.c') -Sources6502 @('src/platform/6502/app/raycast_project_6502.s') -SourcesZ80 @('src/platform/z80/app/raycast_project_z80.asm') -SymbolPrefix project_test -Z80Define PROJECT_Z80_TEST -MaxCycles 2000000000
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-fused -Z80AssemblerDefinitions @('RC_CAST_LOCAL','RC_RECIP_TABLE','RC_CAST_ARGS_STREAM') -Definitions @('RC_CAST_LOCAL','RC_RECIP_TABLE','RC_RATIO_NATIVE','RC_FRACTION_TEST','RC_FUSED_CAST','RC_PROJECT_NATIVE','RC_RAY_CACHE','RC_NATIVE_RAY','RC_NATIVE_RAY_Z80') -Sources ($modelSources+@('src/apps/games/raycast/reciprocal_table.c')) -Sources6502 @('src/platform/6502/app/raycast_arithmetic_6502.s','src/platform/6502/app/raycast_cast_6502.s','src/platform/6502/app/raycast_ray_6502.s','src/platform/6502/app/raycast_project_6502.s') -SourcesZ80 @('src/platform/z80/app/raycast_ratio_z80.asm','tests/games/raycast/fraction_probe_z80.asm','src/platform/z80/app/raycast_arithmetic_z80.asm','src/apps/games/raycast/ray_cached_z80.c','src/platform/z80/app/raycast_ray_z80.asm','src/platform/z80/app/raycast_cast_z80.asm','src/platform/z80/app/raycast_project_z80.asm') -SymbolPrefix rc_test -Z80Define RC_Z80_TEST -MaxCycles 2000000000
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-foreground -Definitions RC_FOREGROUND_COVERAGE -Sources @('tests/games/raycast/foreground_test.c','tests/games/raycast/foreground_reference.c','src/apps/games/raycast/render_mode.c','src/apps/games/raycast/foreground_coverage.c') -Sources6502 @('src/platform/6502/app/raycast_foreground_6502.s','src/platform/6502/app/raycast_even_fill_6502.s') -SourcesZ80 @('src/platform/z80/app/raycast_foreground_z80.asm','src/platform/z80/app/raycast_fill_z80.asm') -SymbolPrefix fg_test -Z80Define FG_Z80_TEST -MaxCycles 2000000000
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-map -Sources @('tests/games/raycast/map_test.c','src/apps/games/raycast/model.c') -SymbolPrefix map_test -Z80Define MAP_Z80_TEST
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-foreground-c -Definitions RC_WALL_CACHE -Sources @('tests/games/raycast/foreground_test.c','tests/games/raycast/foreground_reference.c','src/apps/games/raycast/foreground.c','src/apps/games/raycast/render_mode.c') -SymbolPrefix fg_test -Z80Define FG_Z80_TEST -MaxCycles 2000000000
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-wall-c-full -Definitions @('WALL_TEST_LAST_MODE=1') -Sources @('tests/games/raycast/wall_test.c','tests/games/raycast/wall_reference.c','src/apps/games/raycast/wall.c','src/apps/games/raycast/render_mode.c') -SymbolPrefix wall_test -Z80Define WALL_Z80_TEST -MaxCycles 1500000000
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-wall-c-half -Definitions @('WALL_TEST_FIRST_MODE=1') -Sources @('tests/games/raycast/wall_test.c','tests/games/raycast/wall_reference.c','src/apps/games/raycast/wall.c','src/apps/games/raycast/render_mode.c') -SymbolPrefix wall_test -Z80Define WALL_Z80_TEST -MaxCycles 1500000000
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-model -Sources ($modelSources+@('src/apps/games/raycast/dda.c','src/apps/games/raycast/arithmetic.c')) -SymbolPrefix rc_test -Z80Define RC_Z80_TEST -MaxCycles 2000000000
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-model-native -Definitions RC_NATIVE_DDA -Sources $modelSources -Sources6502 @('src/platform/6502/app/raycast_dda_6502.s','src/platform/6502/app/raycast_arithmetic_6502.s') -SourcesZ80 @('src/platform/z80/app/raycast_dda_z80.asm','src/apps/games/raycast/arithmetic.c') -SymbolPrefix rc_test -Z80Define RC_Z80_TEST -MaxCycles 2000000000
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-wall -Z80AssemblerDefinitions RC_SEAM_SPLIT -Definitions RC_SEAM_SPLIT -Sources @('tests/games/raycast/wall_test.c','tests/games/raycast/wall_reference.c','src/apps/games/raycast/render_mode.c') -Sources6502 @('src/platform/6502/app/raycast_wall_6502.s','src/platform/6502/app/raycast_even_fill_6502.s') -SourcesZ80 @('src/platform/z80/app/raycast_wall_z80.asm','src/platform/z80/app/raycast_fill_z80.asm') -SymbolPrefix wall_test -Z80Define WALL_Z80_TEST -MaxCycles 1500000000
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-wall-plans -AssemblerDefinitions6502 @('RC_WALL_PLANS','RC_PACKED_JOINTS','RC_SEAM_SPLIT') -Z80AssemblerDefinitions @('RC_WALL_PLANS','RC_PACKED_JOINTS','RC_SEAM_SPLIT') -Definitions @('RC_WALL_PLANS','RC_PACKED_JOINTS','RC_SEAM_SPLIT') -Sources @('src/apps/games/raycast/wall_plans.c','tests/games/raycast/wall_test.c','tests/games/raycast/wall_reference.c','src/apps/games/raycast/render_mode.c') -Sources6502 @('src/platform/6502/app/raycast_wall_6502.s','src/platform/6502/app/raycast_even_fill_6502.s') -SourcesZ80 @('src/platform/z80/app/raycast_wall_z80.asm','src/platform/z80/app/raycast_fill_z80.asm') -SymbolPrefix wall_test -Z80Define WALL_Z80_TEST -MaxCycles 1500000000
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-dda -Sources @('tests/games/raycast/dda_test.c','tests/games/raycast/dda_reference.c') -Sources6502 @('src/platform/6502/app/raycast_dda_6502.s') -SourcesZ80 @('src/platform/z80/app/raycast_dda_z80.asm') -SymbolPrefix dda_test -Z80Define DDA_Z80_TEST
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-arithmetic -AssemblerDefinitions6502 RC_RECIP_WIDE8_6502 -Z80AssemblerDefinitions RC_RECIP_TABLE -Definitions RC_RECIP_TABLE -Sources @('tests/games/raycast/arithmetic_test.c','src/apps/games/raycast/reciprocal_table.c') -Sources6502 @('src/platform/6502/app/raycast_arithmetic_6502.s') -SourcesZ80 @('src/platform/z80/app/raycast_arithmetic_z80.asm') -SymbolPrefix arith_test -Z80Define ARITH_Z80_TEST
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-height-c -Definitions RC_HEIGHT_MEMO -Sources @('tests/games/raycast/height_test.c','src/apps/games/raycast/wall_height.c') -Sources6502 @('src/platform/6502/app/raycast_arithmetic_6502.s') -SourcesZ80 @('src/apps/games/raycast/arithmetic.c') -SymbolPrefix height_test -Z80Define HEIGHT_Z80_TEST -MaxCycles 1000000000
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-height-native -AssemblerDefinitions6502 @('RC_HEIGHT_NATIVE','RC_HEIGHT_MEMO_6502','RC_RECIP_WIDE8_6502') -Definitions RC_HEIGHT_MEMO -Sources @('tests/games/raycast/height_test.c') -Sources6502 @('src/platform/6502/app/raycast_arithmetic_6502.s') -SourcesZ80 @('src/platform/z80/app/raycast_height_z80.asm','src/platform/z80/app/raycast_arithmetic_z80.asm') -SymbolPrefix height_test -Z80Define HEIGHT_Z80_TEST -MaxCycles 1000000000
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-span -Sources @('tests/games/raycast/span_test.c','src/apps/common/app_platform_vera_write_span.c') -SymbolPrefix span_test -Z80Define SPAN_Z80_TEST
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-even-rect -Sources @('tests/games/raycast/even_rect_test.c','src/apps/common/app_bitmap_rect.c') -Definitions APP_BITMAP_EVEN_RECT -SymbolPrefix even_rect_test -Z80Define EVEN_RECT_Z80_TEST
    $root=Join-Path $repo 'output/tests/raycast'
    New-Item -ItemType Directory -Force $root | Out-Null
    $asm=Join-Path $root 'span-mmio.s'
    & (Resolve-ToolchainTool -Tool cc65 -Command cc65) --cpu 65C02 --static-locals -Os -D_6502 -DJRE8BOS_APP -Isrc/apps/common -o $asm src/apps/common/app_platform_vera_write_span.c
    if($LASTEXITCODE){throw 'RAYCAST MMIO compilation failed'}
    $code=Get-Content -LiteralPath $asm -Raw
    if($code -notmatch '(?im)^\s*sta\s+\$FE63\s*$' -or $code -match '(?im)^\s*sta\s+\$FE6[03],') {throw 'DATA0 buffer write must remain unindexed'}
    Write-Output 'PASS: unindexed 6502 DATA0 buffer stores'
    }
    if($Guest -or $GuestOnly) {
        if(!$GuestOnly) {
        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1') -Kernel irq -Reference
        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1') -Kernel irq
        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1') -Kernel columns -RegisterBatch -Outi
        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1') -Kernel half-columns -RegisterBatch -Outi
        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1') -Kernel rows -RegisterBatch -Outi
        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1') -Kernel half-rows -RegisterBatch -Outi
        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1') -Kernel rows -RegisterBatch
        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1') -Kernel half-rows -RegisterBatch
        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1') -Kernel rows -RegisterBatch -Reference
        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1') -Kernel half-rows -RegisterBatch -Reference

        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1') -Kernel columns
        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1') -Kernel columns -Reference
        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1') -Kernel half-columns
        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1') -Kernel half-columns -Reference
        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1') -Kernel columns -RegisterBatch
        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1') -Kernel columns -RegisterBatch -Reference
        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1') -Kernel half-columns -RegisterBatch
        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1') -Kernel half-columns -RegisterBatch -Reference
        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1')
        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1') -Reference
        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1') -Kernel sweep
        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1') -Kernel sweep -Reference
        }
        $root=Join-Path $repo 'output/tests/raycast'
        New-Item -ItemType Directory -Force $root | Out-Null
        $exe=Build-HostGuestHarness -Source 'tests/games/raycast/guest.c' -Destination "$root/guest.exe"
        foreach($cpu in $Machine) {
            foreach($module in @('RAYENG','RAYMENU')) {
                $bytes=[IO.File]::ReadAllBytes((Join-Path $repo "output/$cpu/$module.OVL"))
                $base=[BitConverter]::ToUInt16($bytes,8);$size=[BitConverter]::ToUInt16($bytes,10)
                $bss=[BitConverter]::ToUInt16($bytes,14);$bssSize=[BitConverter]::ToUInt16($bytes,16)
                if($base -ne 0x1000 -or $base+$size -gt 0x2600 -or $bss+$bssSize -gt 0x2600 -or $bytes.Length -ne $size+20) {throw "Invalid $cpu $module module bounds"}
            }
            $map=Get-Content "output/$cpu/RAYCAST.map" -Raw
            if($cpu -eq '6502') {
                $match=[regex]::Match($map,'__RAM_LAST__\s+([0-9A-F]+)')
                if(!$match.Success -or [Convert]::ToInt32($match.Groups[1].Value,16) -gt 0x7D00) {throw 'RAYCAST 6502 exceeds the 512-byte stack gate'}
            } else {
                $match=[regex]::Match($map,'__BSS_UNINITIALIZED_head\s*= \$([0-9A-F]+)')
                if(!$match.Success -or [Convert]::ToInt32($match.Groups[1].Value,16) -gt 0x7E00 -or (Get-Item "output/$cpu/RAYCAST.COM").Length -gt (0x7800-0x2D00)) {throw 'RAYCAST Z80 overlaps fixed BSS or boot vectors'}
            }
            $rom="output/rom/$cpu/rom_burn.bin"
            $preference=$ErrorActionPreference
            try {
                $ErrorActionPreference='Continue'
                & $exe $cpu $rom "output/emulator/images/$cpu/sdcard.img" "output/$cpu/RAYCAST.map" "$root/frame" 2>&1 | ForEach-Object {Write-Output "$_"}
                $code=$LASTEXITCODE
            } finally {$ErrorActionPreference=$preference}
            if($code) {throw "RAYCAST $cpu guest failed"}
            if($Faults) {
                foreach($target in @('menu','engine','menu_revision','engine_revision')) {
                    $caseRoot=Join-Path $root ("fault-$cpu-$target-"+[guid]::NewGuid().ToString('N'))
                    $staged=Join-Path $caseRoot 'sd';New-Item -ItemType Directory -Force $staged | Out-Null
                    Copy-Item -Path "output/sd/$cpu/*" -Destination $staged -Recurse
                    if($target -eq 'menu') {Remove-Item -LiteralPath (Join-Path $staged 'GAMES/RAYMENU.OVL')}
                    elseif($target -eq 'engine') {$path=Join-Path $staged 'GAMES/RAYENG.OVL';$bytes=[IO.File]::ReadAllBytes($path);$bytes[$bytes.Length-1]=$bytes[$bytes.Length-1] -bxor 1;[IO.File]::WriteAllBytes($path,$bytes)}
                    else {
                        $module=if($target -eq 'menu_revision'){'RAYMENU'}else{'RAYENG'}
                        $path=Join-Path $staged "GAMES/$module.OVL";$bytes=[IO.File]::ReadAllBytes($path)
                        $api=20+[BitConverter]::ToUInt16($bytes,12)-[BitConverter]::ToUInt16($bytes,8)
                        if($api -lt 20 -or $api+1 -ge $bytes.Length) {throw 'Invalid fixture API offset'}
                        $revision=[BitConverter]::ToUInt16($bytes,$api)-1
                        $bytes[$api]=[byte]($revision -band 255);$bytes[$api+1]=[byte]($revision -shr 8)
                        # Keep the envelope CRC valid: this case must exercise
                        # the game's private ABI guard, not checksum rejection.
                        $crc=0xFFFF
                        foreach($value in [byte[]]($bytes[0..17]+$bytes[20..($bytes.Length-1)])) {
                            $crc=$crc -bxor ([int]$value -shl 8)
                            for($bit=0;$bit -lt 8;$bit++) {
                                $mask=if($crc -band 0x8000){0x1021}else{0}
                                $crc=(($crc -shl 1) -bxor $mask) -band 0xFFFF
                            }
                        }
                        $bytes[18]=[byte]($crc -band 255);$bytes[19]=[byte]($crc -shr 8)
                        [IO.File]::WriteAllBytes($path,$bytes)
                    }
                    $image=Join-Path $caseRoot 'sd.img'
                    & (Join-Path $PSScriptRoot '../build/create_sd_image.ps1') -Source $staged -Destination $image | Out-Null
                    $env:JRE8BOS_RAYCAST_FAULT=$target
                    try {& $exe $cpu $rom $image "output/$cpu/RAYCAST.map" "$root/fault";if($LASTEXITCODE){throw "RAYCAST $cpu $target fault failed"}}
                    finally {Remove-Item Env:JRE8BOS_RAYCAST_FAULT}
                }
            }
        }
    }
} finally {Pop-Location}
