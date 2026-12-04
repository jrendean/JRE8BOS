param([switch]$Guest,[ValidateSet('6502','z80')][string[]]$Machine=@('6502','z80'))
$ErrorActionPreference='Stop'
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name mod-mix -Sources @('tests/mod/mix_test.c','src/apps/app_pcm_mix.c') -SymbolPrefix mod_test -Z80Define MOD_Z80_TEST -Z80Optimization 2
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name mod-engine -Sources @('tests/mod/engine_test.c','src/apps/app_mod.c','src/apps/app_mod_prepare.c') -SymbolPrefix mod_engine_test -Z80Define MOD_ENGINE_Z80_TEST -Z80Optimization 2
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name pcm -Sources @('tests/mod/pcm_test.c','src/apps/app_pcm.c','src/apps/app_platform_vera_pcm.c') -SymbolPrefix pcm_test -Z80Define PCM_Z80_TEST -Z80Optimization 2
if($Guest) {
    . (Join-Path $PSScriptRoot 'toolchain.ps1');Enter-HostCompilerEnvironment
    $repo=Split-Path $PSScriptRoot -Parent;$out=Join-Path $repo 'output/tests'
    Push-Location $repo
    try {
        & cl /nologo /MD /O2 /W4 /WX /D_CRT_SECURE_NO_WARNINGS /Iemulator/include tests/basic/guest.c output/emulator/msvc/jre8emu_core.lib "/Fo$out/" "/Fe$out/mod-guest.exe"
        if($LASTEXITCODE){throw 'MOD guest harness build failed'}
        & (Join-Path $repo 'tests/basic/smoke.ps1') -Executable "$out/mod-guest.exe" -Machine $Machine -Case modplay
    } finally {Pop-Location}
}
