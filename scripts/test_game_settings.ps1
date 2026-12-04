param([switch]$Guest,[ValidateSet('6502','z80')][string[]]$Machine=@('6502','z80'))
$ErrorActionPreference='Stop'
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name game-settings -Sources @('tests/games/settings_test.c','src/apps/app_game_settings.c') -SymbolPrefix settings_test -Z80Define SETTINGS_Z80_TEST
if($Guest) {
    . (Join-Path $PSScriptRoot 'toolchain.ps1');Enter-HostCompilerEnvironment
    $repo=Split-Path $PSScriptRoot -Parent;$out=Join-Path $repo 'output/tests';Push-Location $repo
    try {
        & cl /nologo /MD /O2 /W4 /WX /D_CRT_SECURE_NO_WARNINGS /Iemulator/include tests/basic/guest.c output/emulator/msvc/jre8emu_core.lib "/Fo$out/" "/Fe$out/game-settings-guest.exe"
        if($LASTEXITCODE){throw 'Settings guest build failed'}
        & (Join-Path $repo 'tests/basic/smoke.ps1') -Executable "$out/game-settings-guest.exe" -Machine $Machine -Case gamecfg
    } finally {Pop-Location}
}
