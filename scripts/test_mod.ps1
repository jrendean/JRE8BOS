param([switch]$Guest,[switch]$ProbeOnly,[switch]$LargeOnly,[ValidateSet('6502','z80')][string[]]$Machine=@('6502','z80'),
    [ValidateRange(30,1800)][int]$LargeSeconds=30,[ValidateSet('AIRWOLF.MOD','TAKME.MOD','TAKHOT.MOD')][string]$LargeSong)
$ErrorActionPreference='Stop'
if(($ProbeOnly -or $LargeOnly) -and !$Guest){throw 'ProbeOnly/LargeOnly require Guest'}
if($ProbeOnly -and $LargeOnly){throw 'Select only one focused guest mode'}
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name mod-position -Sources @('tests/mod/position_test.c','src/apps/app_resource_position.c') -SymbolPrefix mod_position_test -Z80Define MOD_POSITION_Z80_TEST -Z80Optimization 2
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name mod-mix -Sources @('tests/mod/mix_test.c','src/apps/app_pcm_mix.c','src/apps/app_pcm_mix_span.c') -SymbolPrefix mod_test -Z80Define MOD_Z80_TEST -Z80Optimization 2
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name mod-mix-native -Sources @('tests/mod/mix_test.c','src/apps/app_pcm_mix.c','src/apps/app_pcm_mix_span.c') -Sources6502 @('src/platform/6502/app/pcm_mix_span_6502.s') -SourcesZ80 @('src/platform/z80/app/pcm_mix_span_z80.asm') -Definitions @('APP_PCM_SPAN_REFERENCE') -SymbolPrefix mod_test -Z80Define MOD_Z80_TEST -Z80Optimization 2
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name mod-engine -Sources @('tests/mod/engine_test.c','src/apps/app_mod.c','src/apps/app_mod_prepare.c') -SymbolPrefix mod_engine_test -Z80Define MOD_ENGINE_Z80_TEST -Z80Optimization 2
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name mod-engine-half -Sources @('tests/mod/engine_test.c','src/apps/app_mod.c','src/apps/app_mod_prepare.c') -Definitions @('APP_MOD_PREPARE_SHIFT=1') -SymbolPrefix mod_engine_test -Z80Define MOD_ENGINE_Z80_TEST -Z80Optimization 2
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name mod-render -Sources @('tests/mod/render_test.c','src/apps/app_mod.c','src/apps/app_mod_prepare.c','src/apps/app_pcm_mix.c','src/apps/app_pcm_mix_span.c') -Definitions @('APP_MOD_PREPARE_SHIFT=1') -SymbolPrefix mod_render_test -Z80Define MOD_RENDER_Z80_TEST -Z80Optimization 2 -MaxCycles 1000000000
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name pcm -Sources @('tests/mod/pcm_test.c','src/apps/app_pcm.c','src/apps/app_platform_vera_pcm.c') -SymbolPrefix pcm_test -Z80Define PCM_Z80_TEST -Z80Optimization 2
if($Guest) {
    & (Join-Path $PSScriptRoot 'build_bank_probe.ps1') -Machine $Machine
    . (Join-Path $PSScriptRoot 'toolchain.ps1');Enter-HostCompilerEnvironment
    $repo=Split-Path $PSScriptRoot -Parent;$out=Join-Path $repo 'output/tests'
    Push-Location $repo
    $oldProbe=$env:JRE8BOS_MOD_PROBE_ONLY;$oldLarge=$env:JRE8BOS_MOD_LARGE_ONLY
    $oldSeconds=$env:JRE8BOS_MOD_LARGE_SECONDS;$oldSong=$env:JRE8BOS_MOD_LARGE_SONG
    try {
        if($ProbeOnly){$env:JRE8BOS_MOD_PROBE_ONLY='1'}
        if($LargeOnly){$env:JRE8BOS_MOD_LARGE_ONLY='1'}
        $env:JRE8BOS_MOD_LARGE_SECONDS="$LargeSeconds";$env:JRE8BOS_MOD_LARGE_SONG=$LargeSong
        & cl /nologo /MD /O2 /W4 /WX /D_CRT_SECURE_NO_WARNINGS /Iemulator/include tests/basic/guest.c output/emulator/msvc/jre8emu_core.lib "/Fo$out/" "/Fe$out/mod-guest.exe"
        if($LASTEXITCODE){throw 'MOD guest harness build failed'}
        & (Join-Path $repo 'tests/basic/smoke.ps1') -Executable "$out/mod-guest.exe" -Machine $Machine -Case modplay
    } finally {$env:JRE8BOS_MOD_PROBE_ONLY=$oldProbe;$env:JRE8BOS_MOD_LARGE_ONLY=$oldLarge;$env:JRE8BOS_MOD_LARGE_SECONDS=$oldSeconds;$env:JRE8BOS_MOD_LARGE_SONG=$oldSong;Pop-Location}
}
