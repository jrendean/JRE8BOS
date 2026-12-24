param([string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{''}))
$ErrorActionPreference='Stop'
# Same portable fixture contract as other SDK consumers: isolated objects,
# real target compilers, stack bounds, bounded simulation and explicit results.
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name 'sprite-load' -Sources @('tests/control/sprite_load_test.c','src/apps/common/app_sprite_load.c') -SymbolPrefix sprite_test -Z80Define SPRITE_Z80_TEST -MaxCycles 1200000000 -ToolRoot $ToolRoot
