param([string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{''}))
$ErrorActionPreference='Stop'
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name input-preferences `
    -Sources @('tests/control/input_preferences_test.c','src/sys/sys_input.c','src/sys/sys_string.c') `
    -SymbolPrefix wheel_test -Z80Define WHEEL_Z80_TEST -MaxCycles 10000000 -MaxCycles6502 10000000 -ToolRoot $ToolRoot
