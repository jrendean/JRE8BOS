param([ValidateSet('c','native')][string[]]$Backend=@('c','native'),[ValidateSet(0,1)][int[]]$Part=@(0,1))
$ErrorActionPreference='Stop'
Push-Location (Split-Path (Split-Path $PSScriptRoot -Parent) -Parent)
try {
    $frameSources=@('tests/games/raycast/frame_rays_test.c','tests/games/raycast/ray_reference.c','src/apps/games/raycast/model.c','src/apps/games/raycast/geometry.c','src/apps/games/raycast/game.c','src/apps/games/raycast/reciprocal_table.c')
    $frameDefines=@('RC_FRAME_RAYS','RC_CAST_LOCAL','RC_RECIP_TABLE','RC_RATIO_NATIVE','RC_FUSED_CAST','RC_PROJECT_NATIVE','RC_RAY_CACHE','RC_NATIVE_RAY','RC_NATIVE_RAY_Z80')
    $frame65=@('src/platform/6502/app/raycast_arithmetic_6502.s','src/platform/6502/app/raycast_cast_6502.s','src/platform/6502/app/raycast_ray_6502.s','src/platform/6502/app/raycast_project_6502.s')
    $frame80=@('src/platform/z80/app/raycast_ratio_z80.asm','src/platform/z80/app/raycast_arithmetic_z80.asm','src/apps/games/raycast/ray_cached_z80.c','src/platform/z80/app/raycast_ray_z80.asm','src/platform/z80/app/raycast_cast_z80.asm','src/platform/z80/app/raycast_project_z80.asm')
    foreach($backend in $Backend) {
        $selectedDefines=$frameDefines;$selected80=$frame80
        $selectedAsm=@('RC_CAST_LOCAL','RC_RECIP_TABLE','RC_RAY_PRODUCT_PAIR');$selected65Asm=@()
        if($backend -eq 'native'){$selectedDefines+='RC_RAY_READY_NATIVE';$selected80+='src/platform/z80/app/raycast_ready_z80.asm'}
        if($backend -eq 'native'){$selectedAsm+=@('RC_CAST_ARGS_STREAM','RC_SINE_NATIVE');$selectedDefines+=@('RC_SINE_NATIVE','RC_CELL_BYTES');$selectedDefines+=@('RC_NATIVE_FRAME_6502','RC_RAY_ABS_CACHE');$selectedAsm+='RC_RAY_ABS_CACHE';$selected65Asm+=@('RC_FRAME_RAYS_6502','RC_RAY_PRODUCT_PAIR_6502','RC_RAY_ZERO_6502','RC_RECIP_WIDE8_6502','RC_RAY_VALID_CLEAR_6502','RC_FRACTION_FAST_6502','RC_SINE_NATIVE')}
        foreach($part in $Part) {
            & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name "raycast-frame-$backend-$part" -Definitions (@("FRAME_PART=$part")+$selectedDefines) -Z80AssemblerDefinitions $selectedAsm -AssemblerDefinitions6502 $selected65Asm -Sources $frameSources -Sources6502 $frame65 -SourcesZ80 $selected80 -SymbolPrefix frame_test -Z80Define FRAME_Z80_TEST -MaxCycles 2000000000
        }
    }
} finally {Pop-Location}
