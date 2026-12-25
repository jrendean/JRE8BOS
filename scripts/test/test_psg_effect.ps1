param([string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{''}))
$ErrorActionPreference='Stop'
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name psg-effect -Sources @('tests/control/psg_effect_test.c','src/apps/common/app_psg_effect.c','src/apps/common/app_vera_audio.c') -SymbolPrefix effect_test -Z80Define EFFECT_Z80_TEST -ToolRoot $ToolRoot
