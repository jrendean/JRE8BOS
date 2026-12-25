param([switch]$Prefetch,[string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{''}))
$ErrorActionPreference='Stop'
# Same portable fixture contract as other SDK consumers: isolated objects,
# real target compilers, stack bounds, bounded simulation and explicit results.
$definitions=@();$name='bitmap-text'
if($Prefetch){$definitions=@('APP_BITMAP_TEXT_PREFETCH');$name+='-prefetch'}
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name $name -Definitions $definitions -Sources @('tests/control/bitmap_text_test.c','src/apps/common/app_bitmap_text.c') -SymbolPrefix text_test -Z80Define TEXT_Z80_TEST -MaxCycles 1200000000 -ToolRoot $ToolRoot
