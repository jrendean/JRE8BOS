param([string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{''}),[switch]$Guest,[ValidateSet('6502','z80')][string[]]$Machine=@('6502','z80'))
$ErrorActionPreference='Stop'
& (Join-Path $PSScriptRoot 'generate_brickrun_assets.ps1') -Check
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name brickrun-model -Sources @('tests/games/brickrun/model_test.c','src/apps/games/brickrun/model.c') -SymbolPrefix model_test -Z80Define MODEL_Z80_TEST -ToolRoot $ToolRoot

& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name bitmap-rect -Sources @('tests/games/brickrun/rect_test.c','src/apps/app_bitmap_rect.c','src/apps/app_platform_vera_span.c','src/apps/app_bitmap.c') -SymbolPrefix rect_test -Z80Define RECT_Z80_TEST -ToolRoot $ToolRoot
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name brickrun-motion -Sources @('tests/games/brickrun/motion_test.c','src/apps/games/brickrun/motion.c','src/apps/app_input_actions.c') -SymbolPrefix motion_test -Z80Define MOTION_Z80_TEST -ToolRoot $ToolRoot
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name game-media -Sources @('tests/games/brickrun/media_test.c','src/apps/app_frame_next.c','src/apps/app_vera_sprite_move.c') -SymbolPrefix media_test -Z80Define MEDIA_Z80_TEST -ToolRoot $ToolRoot
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name brickrun-stress -Sources @('tests/games/brickrun/stress.c','src/apps/games/brickrun/model.c') -SymbolPrefix stress_test -Z80Define STRESS_Z80_TEST -MaxCycles 2000000000
if($Guest){
    . (Join-Path $PSScriptRoot 'toolchain.ps1')
    Enter-HostCompilerEnvironment
    $repoRoot=Split-Path $PSScriptRoot -Parent
    $root=Join-Path $repoRoot 'output/tests';New-Item -ItemType Directory -Force $root | Out-Null
    $library=Join-Path $repoRoot 'output/emulator/msvc/jre8emu_core.lib'
    if(!(Test-Path $library)){throw 'Build the existing emulator core first: make emulator'}
    Push-Location $repoRoot
    try {
        & cl /nologo /MD /O2 /W4 /WX /D_CRT_SECURE_NO_WARNINGS /Iemulator/include tests/basic/guest.c $library "/Fo$root/" "/Fe$root/brickrun-guest.exe"
        if($LASTEXITCODE){throw 'Native guest harness compilation failed'}
        & (Join-Path $repoRoot 'tests/basic/smoke.ps1') -Executable "$root/brickrun-guest.exe" -Machine $Machine -Case brickrun,brickrun-profile
    } finally {Pop-Location}
}
