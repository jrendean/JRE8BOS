param([string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{''}))
$ErrorActionPreference='Stop'
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name resource-eof -Sources @('tests/control/resource_eof_test.c','src/apps/common/app_resource.c','src/apps/common/app_resource_single.c','src/apps/common/app_resource_file.c','src/apps/common/app_resource_position.c') -SymbolPrefix resource_eof -Z80Define RESOURCE_EOF_Z80 -ToolRoot $ToolRoot
