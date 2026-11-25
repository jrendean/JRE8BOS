param([string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{'C:\JRE8BOS-Tools'}),[switch]$Guest)
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot -Parent
$testRoot=Join-Path $repoRoot 'output/tests/basic'
New-Item -ItemType Directory -Force -Path $testRoot | Out-Null
$compiler=Join-Path $ToolRoot 'cc65/bin/cl65.exe'
$objects=@()
foreach($source in @('src/apps/basic/basic.c','tests/basic/test_basic.c')) {
    $object=Join-Path $testRoot ([IO.Path]::GetFileNameWithoutExtension($source)+'.o')
    & $compiler -t sim65c02 -Os -Isrc/apps/basic -c -o $object $source
    if($LASTEXITCODE -ne 0) { throw "BASIC compilation failed: $source" }
    $objects+=$object
}
$binary=Join-Path $testRoot 'basic-tests'
& $compiler -t sim65c02 @objects -o $binary
if($LASTEXITCODE -ne 0) { throw 'BASIC test link failed' }
& (Join-Path $ToolRoot 'cc65/bin/sim65.exe') $binary
if($LASTEXITCODE -ne 0) { throw 'BASIC tests failed' }
if($Guest) {
    $library=Join-Path $repoRoot 'output/emulator/cmake-windows/jre8emu_core.lib'
    if(!(Test-Path -LiteralPath $library)) { throw 'Guest acceptance needs the existing Release CMake emulator core library; see tests/basic/README.md.' }
    $vswhere=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
    $vs=& $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    Import-Module (Join-Path $vs 'Common7/Tools/Microsoft.VisualStudio.DevShell.dll')
    Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
    & cl /nologo /MD /W4 /WX /D_CRT_SECURE_NO_WARNINGS /Isrc/apps/basic src/apps/basic/basic.c tests/basic/test_basic.c "/Fo$testRoot/" "/Fe$testRoot/basic-native.exe"
    if($LASTEXITCODE -ne 0) { throw 'Native BASIC fixture build failed' }
    & (Join-Path $testRoot 'basic-native.exe')
    if($LASTEXITCODE -ne 0) { throw 'Native BASIC fixtures failed' }
    & cl /nologo /MD /O2 /W4 /WX /D_CRT_SECURE_NO_WARNINGS /Iemulator/include tests/basic/guest.c $library "/Fo$testRoot/" "/Fe$testRoot/basic-guest.exe"
    if($LASTEXITCODE -ne 0) { throw 'BASIC guest harness build failed' }
    & (Join-Path $repoRoot 'tests/basic/smoke.ps1') -Executable (Join-Path $testRoot 'basic-guest.exe')
}
