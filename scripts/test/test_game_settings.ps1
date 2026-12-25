param([switch]$Guest,[ValidateSet('6502','z80')][string[]]$Machine=@('6502','z80'))
$ErrorActionPreference='Stop'
& (Join-Path $PSScriptRoot '../build/generate_game_settings.ps1')
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name game-settings -Sources @('tests/games/settings_test.c','src/apps/common/app_game_settings.c','src/apps/common/app_game_settings_v1.c','src/apps/common/app_settings_packet.c') -SymbolPrefix settings_test -Z80Define SETTINGS_Z80_TEST
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name settings-schema -Sources @('tests/games/settings_schema_test.c','src/apps/common/app_game_settings.c','src/apps/common/app_game_settings_load.c','src/apps/common/app_settings_packet.c','src/apps/common/app_settings_encode.c','src/apps/common/app_settings_value.c','src/apps/common/app_settings_read.c','src/apps/common/app_settings_load.c','src/apps/common/app_settings_schema.c') -SymbolPrefix settings_schema_test -Z80Define SETTINGS_SCHEMA_Z80_TEST
if($Guest) {
    & (Join-Path $PSScriptRoot '../build/build_bank_probe.ps1') -Machine $Machine
    . (Join-Path $PSScriptRoot '../common/toolchain.ps1');Enter-HostCompilerEnvironment
    $repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent;$out=Join-Path $repo 'output/tests';Push-Location $repo
    try {
        $null=Build-HostGuestHarness -Destination "$out/game-settings-guest.exe"
        & (Join-Path $repo 'tests/basic/smoke.ps1') -Executable "$out/game-settings-guest.exe" -Machine $Machine -Case gamecfg
    } finally {Pop-Location}
}
