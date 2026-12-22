[CmdletBinding()]
param(
    [switch]$Test,
    [switch]$StaticRuntime,
    [string]$VisualStudioPath,
    [string]$OutDir='output/emulator/msvc'
)

# Native host build. CMake owns the source lists and test registration.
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
$buildRoot = if ([IO.Path]::IsPathRooted($OutDir)) { $OutDir } else {
    Join-Path (Split-Path $emuRoot -Parent) $OutDir
}
$cmake = Get-Command cmake.exe -ErrorAction SilentlyContinue
if (-not $cmake) {
    throw 'Install the C++ CMake tools for Windows component in Visual Studio, or add CMake 3.20+ to PATH.'
}
# NMake keeps executables directly in the build directory, preserving launcher paths.
$runtime=if($StaticRuntime){'ON'}else{'OFF'}
& $cmake.Source -S $emuRoot -B $buildRoot -G 'NMake Makefiles' -DCMAKE_BUILD_TYPE=Release -DCMAKE_EXPORT_COMPILE_COMMANDS=ON "-DJRE8EMU_STATIC_RUNTIME=$runtime"
if ($LASTEXITCODE -ne 0) { throw 'Emulator CMake configuration failed.' }
& $cmake.Source --build $buildRoot
if ($LASTEXITCODE -ne 0) { throw 'Emulator build failed.' }
if ($Test) {
    $ctest = Join-Path (Split-Path $cmake.Source -Parent) 'ctest.exe'
    & $ctest --test-dir $buildRoot --output-on-failure
    if ($LASTEXITCODE -ne 0) { throw 'Emulator tests failed.' }
}
