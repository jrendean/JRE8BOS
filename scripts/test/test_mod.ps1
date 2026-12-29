param([switch]$Guest,[switch]$ControlsOnly,[switch]$ProbeOnly,[switch]$LargeOnly,[switch]$WarmOnly,[switch]$CorpusOnly,[switch]$EofOnly,[ValidateSet('6502','z80')][string[]]$Machine=@('6502','z80'),
    [ValidateRange(30,1800)][int]$LargeSeconds=30,[ValidateSet('AIRWOLF.MOD','TAKME.MOD','TAKHOT.MOD','BLADERAV.MOD','KRULL.MOD','MACGYVER.MOD','RED.MOD','RIGITAL.MOD','ROCKYTOP.MOD','T2.MOD')][string]$LargeSong)
$ErrorActionPreference='Stop'
if(($ControlsOnly -or $ProbeOnly -or $LargeOnly -or $WarmOnly -or $CorpusOnly -or $EofOnly) -and !$Guest){throw 'Focused modes require Guest'}
if(([int][bool]$ControlsOnly+[int][bool]$ProbeOnly+[int][bool]$LargeOnly+[int][bool]$WarmOnly+[int][bool]$CorpusOnly+[int][bool]$EofOnly) -gt 1){throw 'Select only one focused guest mode'}
function Invoke-ModControlsFixtures {
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name pcm-stereo -Sources @('tests/mod/pcm_test.c','src/apps/utils/app_pcm.c','src/apps/utils/app_pcm_planar.c') -Definitions @('APP_PCM_CHANNELS=2') -SymbolPrefix pcm_test -Z80Define PCM_Z80_TEST -Z80Optimization 2
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name mod-ui -Sources @('tests/mod/ui_test.c','src/apps/utils/app_mod_ui.c') -SymbolPrefix mod_ui_test -Z80Define MOD_UI_Z80_TEST -Z80Optimization 2
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name mod-engine-half -Sources @('tests/mod/engine_test.c','src/apps/utils/app_mod.c','src/apps/utils/app_mod_fx.c','src/apps/utils/app_mod_prepare.c') -Definitions @('APP_MOD_PREPARE_SHIFT=1') -SymbolPrefix mod_engine_test -Z80Define MOD_ENGINE_Z80_TEST -Z80Optimization 2
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name mod-engine-full -Sources @('tests/mod/engine_test.c','src/apps/utils/app_mod.c','src/apps/utils/app_mod_fx.c','src/apps/utils/app_mod_prepare.c') -Definitions @('APP_MOD_PREPARE_SHIFT=0') -SymbolPrefix mod_engine_test -Z80Define MOD_ENGINE_Z80_TEST -Z80Optimization 2
}
if(!$ControlsOnly) { & (Join-Path $PSScriptRoot 'test_resource.ps1') }
if(!$WarmOnly -and !$EofOnly -and !$ControlsOnly) {
Invoke-ModControlsFixtures
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name pcm-bank-copy -Sources @('tests/mod/bank_copy_test.c') -SourcesZ80 @('src/platform/z80/sys/memory_bank_copy_z80.asm') -SymbolPrefix bank_copy_test -Z80Define BANK_COPY_Z80_TEST -Z80Optimization 2
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name mod-position -Sources @('tests/mod/position_test.c','src/apps/common/app_resource_position.c') -SymbolPrefix mod_position_test -Z80Define MOD_POSITION_Z80_TEST -Z80Optimization 2
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name mod-mix -Sources @('tests/mod/mix_test.c','src/apps/utils/app_pcm_mix.c','src/apps/utils/app_pcm_mix_span.c') -SymbolPrefix mod_test -Z80Define MOD_Z80_TEST -Z80Optimization 2
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name mod-mix-native -Sources @('tests/mod/mix_test.c','src/apps/utils/app_pcm_mix.c','src/apps/utils/app_pcm_mix_span.c') -Sources6502 @('src/platform/6502/app/pcm_mix_span_6502.s') -SourcesZ80 @('src/platform/z80/app/pcm_mix_span_z80.asm') -Definitions @('APP_PCM_SPAN_REFERENCE') -SymbolPrefix mod_test -Z80Define MOD_Z80_TEST -Z80Optimization 2
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name mod-engine -Sources @('tests/mod/engine_test.c','src/apps/utils/app_mod.c','src/apps/utils/app_mod_fx.c','src/apps/utils/app_mod_prepare.c') -SymbolPrefix mod_engine_test -Z80Define MOD_ENGINE_Z80_TEST -Z80Optimization 2
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name mod-effects -Sources @('tests/mod/effects_test.c','src/apps/utils/app_mod.c','src/apps/utils/app_mod_fx.c','src/apps/utils/app_mod_prepare.c') -SymbolPrefix mod_fx_test -Z80Define MOD_FX_Z80_TEST -Z80Optimization 2
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name mod-render -Sources @('tests/mod/render_test.c','src/apps/utils/app_mod.c','src/apps/utils/app_mod_fx.c','src/apps/utils/app_mod_prepare.c','src/apps/utils/app_pcm_mix.c','src/apps/utils/app_pcm_mix_span.c') -Definitions @('APP_MOD_PREPARE_SHIFT=1') -SymbolPrefix mod_render_test -Z80Define MOD_RENDER_Z80_TEST -Z80Optimization 2 -MaxCycles 1000000000
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name pcm -Sources @('tests/mod/pcm_test.c','src/apps/utils/app_pcm.c','src/apps/common/app_platform_vera_pcm.c') -SymbolPrefix pcm_test -Z80Define PCM_Z80_TEST -Z80Optimization 2
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name mod-stereo -Sources @('tests/mod/stereo_test.c','src/apps/utils/app_pcm_mix.c','src/apps/utils/app_pcm_mix_span.c') -Definitions @('APP_PCM_CHANNELS=2') -SymbolPrefix mod_stereo_test -Z80Define MOD_STEREO_Z80_TEST -Z80Optimization 2
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name mod-stereo-native -Sources @('tests/mod/stereo_test.c','src/apps/utils/app_pcm_mix.c') -Sources6502 @('src/platform/6502/app/pcm_mix_span_6502.s') -SourcesZ80 @('src/platform/z80/app/pcm_mix_span_z80.asm') -Definitions @('APP_PCM_CHANNELS=2') -SymbolPrefix mod_stereo_test -Z80Define MOD_STEREO_Z80_TEST -Z80Optimization 2
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name mod-render-stereo -Sources @('tests/mod/render_test.c','src/apps/utils/app_mod.c','src/apps/utils/app_mod_fx.c','src/apps/utils/app_mod_prepare.c','src/apps/utils/app_pcm_mix.c','src/apps/utils/app_pcm_mix_span.c') -Definitions @('APP_MOD_PREPARE_SHIFT=1','APP_PCM_CHANNELS=2') -SymbolPrefix mod_render_test -Z80Define MOD_RENDER_Z80_TEST -Z80Optimization 2 -MaxCycles 2000000000
}
# Each current native rate also gets a complete portable render against a
# separate mathematical oracle. One fixture per rate avoids the cycle cap.
if(!$WarmOnly -and !$EofOnly -and !$ControlsOnly) {
    $player=Get-Content (Join-Path $PSScriptRoot '../../src/apps/utils/modplay.c') -Raw
    $rates=@([regex]::Matches($player,'(?m)^#define MODPLAY_RATE (\d+)') | ForEach-Object {[int]$_.Groups[1].Value})
    foreach($reference in (& (Join-Path $PSScriptRoot '../../tests/mod/reference_probe.ps1') -Rate ($rates | Select-Object -Unique))) {
        & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name "mod-render-rate$($reference.Rate)" -Sources @('tests/mod/render_test.c','src/apps/utils/app_mod.c','src/apps/utils/app_mod_fx.c','src/apps/utils/app_mod_prepare.c','src/apps/utils/app_pcm_mix.c','src/apps/utils/app_pcm_mix_span.c') -Definitions @('APP_MOD_PREPARE_SHIFT=1','APP_PCM_CHANNELS=2',"MOD_RENDER_RATE=$($reference.Rate)","MOD_RENDER_BYTES=$($reference.Bytes)UL","MOD_RENDER_HASH=0x$($reference.Hash)UL") -SymbolPrefix mod_render_test -Z80Define MOD_RENDER_Z80_TEST -Z80Optimization 2 -MaxCycles 2000000000
    }
}
if($ControlsOnly) { Invoke-ModControlsFixtures }
if($Guest) {
    if(!$EofOnly) { & (Join-Path $PSScriptRoot '../build/build_bank_probe.ps1') -Machine $Machine }
    . (Join-Path $PSScriptRoot '../common/toolchain.ps1');Enter-HostCompilerEnvironment
    $repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent;$out=Join-Path $repo 'output/tests'
    Push-Location $repo
    $oldProbe=$env:JRE8BOS_MOD_PROBE_ONLY;$oldLarge=$env:JRE8BOS_MOD_LARGE_ONLY
    $oldWarm=$env:JRE8BOS_MOD_WARM_ONLY;$oldCorpus=$env:JRE8BOS_MOD_CORPUS_ONLY
    $oldEof=$env:JRE8BOS_MOD_EOF_ONLY;$oldControls=$env:JRE8BOS_MOD_CONTROLS_ONLY
    $oldSeconds=$env:JRE8BOS_MOD_LARGE_SECONDS;$oldSong=$env:JRE8BOS_MOD_LARGE_SONG
    try {
        $env:JRE8BOS_MOD_CONTROLS_ONLY=if($ControlsOnly){'1'}else{$null}
        $env:JRE8BOS_MOD_PROBE_ONLY=if($ProbeOnly){'1'}else{$null}
        $env:JRE8BOS_MOD_EOF_ONLY=if($EofOnly){'1'}else{$null}
        $env:JRE8BOS_MOD_LARGE_ONLY=if($LargeOnly){'1'}else{$null}
        $env:JRE8BOS_MOD_WARM_ONLY=if($WarmOnly){'1'}else{$null}
        $env:JRE8BOS_MOD_CORPUS_ONLY=if($CorpusOnly){'1'}else{$null}
        $env:JRE8BOS_MOD_LARGE_SECONDS="$LargeSeconds";$env:JRE8BOS_MOD_LARGE_SONG=$LargeSong
        $null=Build-HostGuestHarness -Destination "$out/mod-guest.exe"
        & (Join-Path $repo 'tests/basic/smoke.ps1') -Executable "$out/mod-guest.exe" -Machine $Machine -Case modplay
    } finally {$env:JRE8BOS_MOD_CONTROLS_ONLY=$oldControls;$env:JRE8BOS_MOD_EOF_ONLY=$oldEof;$env:JRE8BOS_MOD_PROBE_ONLY=$oldProbe;$env:JRE8BOS_MOD_LARGE_ONLY=$oldLarge;$env:JRE8BOS_MOD_WARM_ONLY=$oldWarm;$env:JRE8BOS_MOD_CORPUS_ONLY=$oldCorpus;$env:JRE8BOS_MOD_LARGE_SECONDS=$oldSeconds;$env:JRE8BOS_MOD_LARGE_SONG=$oldSong;Pop-Location}
}
