param([string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{''}),[switch]$Guest)
$ErrorActionPreference='Stop'
$fixture=Join-Path $PSScriptRoot 'test_portable_fixture.ps1'
& $fixture -Name vi-lifecycle -Sources @('tests/vi/lifecycle_test.c') -SymbolPrefix vi_lifecycle -Z80Define VI_LIFECYCLE_Z80 -ToolRoot $ToolRoot
& $fixture -Name vi -Sources @('tests/vi/model_test.c','src/apps/os/vi/vi_model.c','src/apps/common/app_editor_command.c','src/apps/common/app_editor_model.c','src/apps/common/app_editor_search.c','src/apps/common/app_editor_buffers.c','src/apps/common/app_text_buffer.c') -Definitions @('APP_EDITOR_SLOT_BYTES=64','APP_EDITOR_PORTABLE_SCRATCH') -Z80LoadAddress 0x200 -Cc65Options @('--static-locals','-Os') -SymbolPrefix vi_test -Z80Define VI_MODEL_Z80 -MaxCycles 1200000000 -MaxCycles6502 1200000000 -ToolRoot $ToolRoot
if($Guest) { & (Join-Path $PSScriptRoot 'test_vi_guest.ps1') }
