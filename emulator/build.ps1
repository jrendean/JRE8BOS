[CmdletBinding()]
param(
    [switch]$Test,
    [string]$VisualStudioPath
)

# Independent host build: MSVC + Windows SDK; no guest toolchains or CMake needed.
# A normal PowerShell session is sufficient; initialize VS's x64 environment.
$ErrorActionPreference = 'Stop'
if ($VisualStudioPath -or -not (Get-Command cl.exe -ErrorAction SilentlyContinue) -or
    -not $env:WindowsSdkDir -or $env:VSCMD_ARG_TGT_ARCH -ne 'x64') {
    if (-not $VisualStudioPath) {
        $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
        if (-not (Test-Path -LiteralPath $vswhere)) {
            throw 'Visual Studio discovery is unavailable. Supply -VisualStudioPath or use an x64 Visual Studio developer shell.'
        }
        $VisualStudioPath = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if ($LASTEXITCODE -ne 0 -or -not $VisualStudioPath) {
            throw 'Install Desktop development with C++ in Visual Studio, including MSVC x64/x86 tools and a Windows SDK.'
        }
    }
    $devShell = Join-Path $VisualStudioPath 'Common7/Tools/Microsoft.VisualStudio.DevShell.dll'
    if (-not (Test-Path -LiteralPath $devShell)) {
        throw "Visual Studio developer shell is missing: $devShell"
    }
    Import-Module -Name $devShell
    Enter-VsDevShell -VsInstallPath $VisualStudioPath -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
}
if (-not (Get-Command cl.exe -ErrorAction SilentlyContinue) -or -not $env:WindowsSdkDir) {
    throw 'The MSVC/Windows SDK environment is incomplete. Modify Visual Studio to install Desktop development with C++, or repair that workload.'
}
$emuRoot = $PSScriptRoot
$buildRoot = Join-Path (Split-Path $emuRoot -Parent) 'output/emulator/msvc'
New-Item -ItemType Directory -Force -Path $buildRoot | Out-Null
$sources = @(
    (Join-Path $emuRoot 'src/core/machine.c'),
    (Join-Path $emuRoot 'src/core/scheduler.c'),
    (Join-Path $emuRoot 'src/core/runner.c'),
    (Join-Path $emuRoot 'src/core/rom.c'),
    (Join-Path $emuRoot 'src/cpu/w65c02.c'),
    (Join-Path $emuRoot 'src/cpu/cpu.c'),
    (Join-Path $emuRoot 'src/cpu/z80.c'),
    (Join-Path $emuRoot 'src/machines/board.c'),
    (Join-Path $emuRoot 'src/devices/mmu.c'),
    (Join-Path $emuRoot 'src/devices/uart.c'),
    (Join-Path $emuRoot 'src/devices/vera.c'),
    (Join-Path $emuRoot 'src/devices/sd.c'),
    (Join-Path $emuRoot 'src/devices/gpio.c'),
    (Join-Path $emuRoot 'src/devices/rtc.c'),
    (Join-Path $emuRoot 'src/devices/video.c'),
    (Join-Path $emuRoot 'src/devices/lcd.c'),
    (Join-Path $emuRoot 'src/devices/audio.c'),
    (Join-Path $emuRoot 'src/core/host_input.c')
)
Push-Location $buildRoot
try {
    $flags = @('/nologo', '/std:c11', '/W4', '/WX', '/D_CRT_SECURE_NO_WARNINGS', "/I$emuRoot/include")
    & cl.exe @flags @sources (Join-Path $emuRoot 'src/frontend/headless/main.c') '/Fe:jre8emu.exe'
    if ($LASTEXITCODE -ne 0) { throw 'Emulator compilation failed.' }
    Write-Host "Built native Windows emulator: $buildRoot/jre8emu.exe"
    & cl.exe @flags '/O2' @sources (Join-Path $emuRoot 'src/frontend/desktop/main.c') (Join-Path $emuRoot 'src/frontend/desktop/audio_win32.c') (Join-Path $emuRoot 'src/frontend/desktop/settings.c') '/Fe:jre8emu-desktop.exe' '/link' 'user32.lib' 'gdi32.lib' 'winmm.lib' 'comdlg32.lib' '/SUBSYSTEM:WINDOWS' '/ENTRY:mainCRTStartup'
    if ($LASTEXITCODE -ne 0) { throw 'Desktop compilation failed.' }
    Write-Host "Built native Windows desktop: $buildRoot/jre8emu-desktop.exe"
    & cl.exe @flags '/O2' @sources (Join-Path $emuRoot 'tests/test_vera_apps.c') '/Fe:jre8emu_app_tests.exe'
    if ($LASTEXITCODE -ne 0) { throw 'VERA app harness compilation failed.' }
    if ($Test) {
        & cl.exe @flags (Join-Path $emuRoot 'src/frontend/desktop/settings.c') (Join-Path $emuRoot 'tests/test_settings_win32.c') '/Fe:jre8emu_settings_tests.exe' '/link' 'user32.lib' 'comdlg32.lib' 'gdi32.lib'
        if ($LASTEXITCODE -ne 0) { throw 'Settings test compilation failed.' }
        & './jre8emu_settings_tests.exe'
        if ($LASTEXITCODE -ne 0) { throw 'Settings tests failed.' }
        & cl.exe @flags @sources (Join-Path $emuRoot 'tests/test_machine.c') '/Fe:jre8emu_tests.exe'
        if ($LASTEXITCODE -ne 0) { throw 'Test compilation failed.' }
        & './jre8emu_tests.exe'
        if ($LASTEXITCODE -ne 0) { throw 'Board/MMU tests failed.' }
        & cl.exe @flags @sources (Join-Path $emuRoot 'tests/test_runtime.c') '/Fe:jre8emu_runtime_tests.exe'
        if ($LASTEXITCODE -ne 0) { throw 'Runtime test compilation failed.' }
        & './jre8emu_runtime_tests.exe'
        if ($LASTEXITCODE -ne 0) { throw 'CPU/scheduler tests failed.' }
        & cl.exe @flags @sources (Join-Path $emuRoot 'tests/test_uart.c') '/Fe:jre8emu_uart_tests.exe'
        if ($LASTEXITCODE -ne 0) { throw 'UART test compilation failed.' }
        & './jre8emu_uart_tests.exe'
        if ($LASTEXITCODE -ne 0) { throw 'UART tests failed.' }
        & cl.exe @flags @sources (Join-Path $emuRoot 'tests/test_devices.c') '/Fe:jre8emu_device_tests.exe'
        if ($LASTEXITCODE -ne 0) { throw 'Device test compilation failed.' }
        & './jre8emu_device_tests.exe'
        if ($LASTEXITCODE -ne 0) { throw 'Device tests failed.' }
        & cl.exe @flags @sources (Join-Path $emuRoot 'tests/test_z80.c') '/Fe:jre8emu_z80_tests.exe'
        if ($LASTEXITCODE -ne 0) { throw 'Z80 test compilation failed.' }
        & './jre8emu_z80_tests.exe'
        if ($LASTEXITCODE -ne 0) { throw 'Z80 tests failed.' }
        & cl.exe @flags @sources (Join-Path $emuRoot 'tests/test_presentation.c') '/Fe:jre8emu_presentation_tests.exe'
        if ($LASTEXITCODE -ne 0) { throw 'Presentation test compilation failed.' }
        & './jre8emu_presentation_tests.exe'
        if ($LASTEXITCODE -ne 0) { throw 'Presentation tests failed.' }
        foreach ($profile in @('6502', 'z80')) {
            & './jre8emu.exe' --machine $profile
            if ($LASTEXITCODE -ne 0) { throw "Profile check failed: $profile" }
        }
        & './jre8emu.exe' --machine invalid
        if ($LASTEXITCODE -ne 2) { throw 'Unknown profile was not rejected.' }
        & cl.exe @flags @sources (Join-Path $emuRoot 'tests/test_vera_timing.c') '/Fe:jre8emu_vera_timing_tests.exe'
        if ($LASTEXITCODE -ne 0) { throw 'VERA timing test compilation failed.' }
        & './jre8emu_vera_timing_tests.exe'
        if ($LASTEXITCODE -ne 0) { throw 'VERA timing tests failed.' }
        Write-Host 'All native Windows emulator checks passed.'
    }
} finally {
    Pop-Location
}
