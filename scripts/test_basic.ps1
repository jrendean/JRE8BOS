param([string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{'C:\JRE8BOS-Tools'}),[switch]$Guest,[switch]$Faults,[switch]$FlowOnly,[switch]$IoOnly,[switch]$ArraysOnly,[switch]$Full,[switch]$Benchmark,[ValidateSet('6502','z80')][string[]]$Machine=@('6502','z80'))
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot -Parent
$testRoot=Join-Path $repoRoot 'output/tests/basic'
New-Item -ItemType Directory -Force -Path $testRoot | Out-Null
$compiler=Join-Path $ToolRoot 'cc65/bin/cl65.exe'
$objects=@()
foreach($source in @('src/apps/basic/basic.c','src/apps/basic/basic_value.c','src/apps/basic/basic_io.c','tests/basic/test_basic.c')) {
    $object=Join-Path $testRoot ([IO.Path]::GetFileNameWithoutExtension($source)+'.o')
    & $compiler -t sim65c02 -Os -DBASIC_PROGRAM_BYTES=2048 -Isrc/apps/basic -Isrc/apps -c -o $object $source
    if($LASTEXITCODE -ne 0) { throw "BASIC compilation failed: $source" }
    $objects+=$object
}
$binary=Join-Path $testRoot 'basic-tests'
& $compiler -t sim65c02 @objects -o $binary
if($LASTEXITCODE -ne 0) { throw 'BASIC test link failed' }
& (Join-Path $ToolRoot 'cc65/bin/sim65.exe') $binary
if($LASTEXITCODE -ne 0) { throw 'BASIC tests failed' }
if($Guest) {
    foreach($board in $Machine) {
        $probe=Join-Path $testRoot "$board-bank.COM"
        if($board -eq '6502') {
            & $compiler --cpu 65C02 -t none -Os -D_6502 -DJRE8BOS_APP -Isrc/include -Isrc/apps `
                src/platform/6502/app/transient_start.s src/platform/6502/app/app_syscall.s tests/basic/bank_api.c `
                -C src/platform/6502/app/transient.cfg -o $probe
        } else {
            & (Join-Path $ToolRoot 'z88dk/bin/zcc.exe') +z80 --no-crt -SO3 --opt-code-size -D_Z80 -DJRE8BOS_APP -Isrc/include -Isrc/apps `
                output/z80/basic-build/stub-memory.asm src/platform/z80/app/transient_start.asm src/platform/z80/app/app_syscall.asm `
                tests/basic/bank_api.c -bn $probe
        }
        if($LASTEXITCODE -ne 0) { throw "Bank API probe build failed: $board" }
    }
    $library=Join-Path $repoRoot 'output/emulator/cmake-windows/jre8emu_core.lib'
    if(!(Test-Path -LiteralPath $library)) { throw 'Guest acceptance needs the existing Release CMake emulator core library; see tests/basic/README.md.' }
    $vswhere=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
    $vs=& $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    Import-Module (Join-Path $vs 'Common7/Tools/Microsoft.VisualStudio.DevShell.dll')
    Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
    & cl /nologo /MD /W4 /WX /D_CRT_SECURE_NO_WARNINGS /Isrc/apps/basic /Isrc/apps src/apps/basic/basic.c src/apps/basic/basic_value.c src/apps/basic/basic_io.c tests/basic/test_basic.c "/Fo$testRoot/" "/Fe$testRoot/basic-native.exe"
    if($LASTEXITCODE -ne 0) { throw 'Native BASIC fixture build failed' }
    & (Join-Path $testRoot 'basic-native.exe')
    if($LASTEXITCODE -ne 0) { throw 'Native BASIC fixtures failed' }
    & cl /nologo /MD /O2 /W4 /WX /D_CRT_SECURE_NO_WARNINGS /Iemulator/include tests/basic/guest.c $library "/Fo$testRoot/" "/Fe$testRoot/basic-guest.exe"
    if($LASTEXITCODE -ne 0) { throw 'BASIC guest harness build failed' }
    & (Join-Path $repoRoot 'tests/basic/smoke.ps1') -Executable (Join-Path $testRoot 'basic-guest.exe') -Faults:$Faults -FlowOnly:$FlowOnly -IoOnly:$IoOnly -ArraysOnly:$ArraysOnly -Full:$Full -Benchmark:$Benchmark -Machine $Machine
}
