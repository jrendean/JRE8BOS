param([string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{''}),[switch]$Guest,[switch]$Faults,[switch]$FlowOnly,[switch]$IoOnly,[switch]$ArraysOnly,[switch]$StringsOnly,[switch]$FunctionsOnly,[switch]$ConversionsOnly,[switch]$Full,[switch]$Benchmark,[ValidateSet('6502','z80')][string[]]$Machine=@('6502','z80'))
. (Join-Path $PSScriptRoot 'toolchain.ps1')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot -Parent
$testRoot=Join-Path $repoRoot 'output/tests/basic'
New-Item -ItemType Directory -Force -Path $testRoot | Out-Null
$compiler=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command cl65
$objects=@()
foreach($source in @('src/apps/app_random.c','src/apps/app_capabilities.c','src/apps/basic/basic.c','src/apps/basic/basic_line_number.c','src/apps/basic/basic_report.c','src/apps/basic/basic_prepare.c','src/apps/basic/basic_value.c','src/apps/basic/basic_io.c','src/apps/basic/basic_string.c','src/apps/basic/basic_string_store.c','src/apps/basic/basic_string_target.c','src/apps/basic/basic_string_mail.c','src/apps/basic/basic_memory.c','src/apps/basic/basic_string_commit.c','src/apps/basic/basic_string_execute.c')) {
    $object=Join-Path $testRoot ([IO.Path]::GetFileNameWithoutExtension($source)+'.o')
    & $compiler -t sim65c02 -Os -DBASIC_PROGRAM_BYTES=512 -DBASIC_STRING_BYTES=13981 -Isrc/apps/basic -Isrc/apps -c -o $object $source
    if($LASTEXITCODE -ne 0) { throw "BASIC compilation failed: $source" }
    $objects+=$object
}
foreach($fixture in @('basic','if','flow','flow-io','data','input','functions','conversions','strings','arrays','compare','mutation','strarray','devices')) {
    $defines=@(if($fixture -eq 'devices'){'-DBASIC_DEVICE_TESTS'}elseif($fixture -eq 'compare'){'-DBASIC_COMPARE_TESTS'}elseif($fixture -eq 'mutation'){'-DBASIC_MUTATION_TESTS'}elseif($fixture -eq 'strarray'){'-DBASIC_STRARRAY_TESTS'}elseif($fixture -eq 'arrays'){'-DBASIC_ARRAY_TESTS'}elseif($fixture -eq 'strings'){'-DBASIC_STRING_TESTS'}elseif($fixture -eq 'input'){'-DBASIC_INPUT_TESTS'}elseif($fixture -eq 'functions'){@('-DBASIC_FUNCTION_TESTS','-DBASIC_SUBSTRING_TESTS')}elseif($fixture -eq 'conversions'){'-DBASIC_FUNCTION_TESTS'}elseif($fixture -eq 'if'){'-DBASIC_IF_TESTS'}elseif($fixture -eq 'data'){@('-DBASIC_FLOW_TESTS','-DBASIC_FLOW_IO_TESTS','-DBASIC_DATA_TESTS')}elseif($fixture -eq 'flow-io'){@('-DBASIC_FLOW_TESTS','-DBASIC_FLOW_IO_TESTS')}elseif($fixture -eq 'flow'){'-DBASIC_FLOW_TESTS'})
    $fixtureObject=Join-Path $testRoot "$fixture-fixture.o"
    & $compiler -t sim65c02 -Os -DBASIC_PROGRAM_BYTES=512 -DBASIC_STRING_BYTES=13981 -Isrc/apps/basic -Isrc/apps @defines -c -o $fixtureObject tests/basic/test_basic.c
    if($LASTEXITCODE -ne 0) { throw "BASIC fixture compilation failed: $fixture" }
    $binary=Join-Path $testRoot "$fixture-tests"
    # The monolithic simulator fixture has no guest overlays. Reserve 1 KiB
    # for its software stack; production retains the independent 512-byte gate.
    & $compiler -t sim65c02 -Wl '-D,__STACKSIZE__=1024' @objects $fixtureObject -o $binary
    if($LASTEXITCODE -ne 0) { throw "BASIC test link failed: $fixture" }
    & (Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command sim65) $binary
    if($LASTEXITCODE -ne 0) { throw "BASIC tests failed: $fixture" }
}
& (Join-Path $PSScriptRoot 'test_basic_media.ps1') -ToolRoot $ToolRoot
& (Join-Path $PSScriptRoot 'test_bitmap_scroll.ps1') -ToolRoot $ToolRoot
& (Join-Path $PSScriptRoot 'test_overlay_read.ps1') -ToolRoot $ToolRoot
$filesFixture=Join-Path $testRoot 'files-tests'
$filesBuild=Invoke-Cc65Build -Compiler $compiler -CompilerArguments @('-t','sim65c02','-Os','-Isrc/include','-Isrc/apps','tests/basic/files_test.c','-o',$filesFixture) -BaseDirectory $repoRoot
if($filesBuild -ne 0) { throw 'BASIC FILES fixture build failed' }
& (Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command sim65) $filesFixture
if($LASTEXITCODE -ne 0) { throw 'BASIC FILES fixture failed' }
$textFixture=Join-Path $testRoot 'text-read-tests'
$randomFixture=Join-Path $testRoot 'random-tests'
$randomBuild=Invoke-Cc65Build -Compiler $compiler -CompilerArguments @('-t','sim65c02','-Os','-Isrc/apps','src/apps/app_random.c','tests/basic/random_test.c','-o',$randomFixture) -BaseDirectory $repoRoot
if($randomBuild -ne 0) { throw 'Shared random fixture build failed' }
& (Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command sim65) $randomFixture
if($LASTEXITCODE -ne 0) { throw 'Shared random fixture failed' }
$textBuild=Invoke-Cc65Build -Compiler $compiler -CompilerArguments @('-t','sim65c02','-Os','-Isrc/include','-Isrc/apps','tests/basic/text_read_test.c','-o',$textFixture) -BaseDirectory $repoRoot
if($textBuild -ne 0) { throw 'Shared text reader fixture build failed' }
& (Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command sim65) $textFixture
if($LASTEXITCODE -ne 0) { throw 'Shared text reader fixture failed' }
if($Guest) {
    foreach($board in $Machine) {
        $probe=Join-Path $testRoot "$board-bank.COM"
        if($board -eq '6502') {
            & $compiler --cpu 65C02 -t none -Os -D_6502 -DJRE8BOS_APP -Isrc/include -Isrc/apps `
                src/platform/6502/app/transient_start.s src/platform/6502/app/app_syscall.s tests/basic/bank_api.c `
                -C src/platform/6502/app/transient.cfg -o $probe
        } else {
            & (Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command zcc) +z80 --no-crt -SO3 --opt-code-size -D_Z80 -DJRE8BOS_APP -Isrc/include -Isrc/apps `
                output/z80/basic-build/stub-memory.asm src/platform/z80/app/transient_start.asm src/platform/z80/app/app_syscall.asm `
                tests/basic/bank_api.c -bn $probe
        }
        if($LASTEXITCODE -ne 0) { throw "Bank API probe build failed: $board" }
    }
    $library=Join-Path $repoRoot 'output/emulator/msvc/jre8emu_core.lib'
    if(!(Test-Path -LiteralPath $library)) { throw 'Guest acceptance needs the emulator core library. Run make emulator first; see tests/basic/README.md.' }
    $vswhere=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
    $vs=& $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    Import-Module (Join-Path $vs 'Common7/Tools/Microsoft.VisualStudio.DevShell.dll')
    Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
    $filesNative=Join-Path $testRoot 'files-native.exe'
    & cl /nologo /MD /W4 /WX /D_CRT_SECURE_NO_WARNINGS /Isrc/include /Isrc/apps tests/basic/files_test.c "/Fo$testRoot/" "/Fe$filesNative"
    if($LASTEXITCODE -ne 0) { throw 'Native BASIC FILES fixture build failed' }
    & $filesNative
    if($LASTEXITCODE -ne 0) { throw 'Native BASIC FILES fixture failed' }
    $randomNative=Join-Path $testRoot 'random-native.exe'
    & cl /nologo /MD /W4 /WX /D_CRT_SECURE_NO_WARNINGS /Isrc/apps src/apps/app_random.c tests/basic/random_test.c "/Fo$testRoot/" "/Fe$randomNative"
    if($LASTEXITCODE -ne 0) { throw 'Native random fixture build failed' }
    & $randomNative
    if($LASTEXITCODE -ne 0) { throw 'Native random fixture failed' }
    $textNative=Join-Path $testRoot 'text-read-native.exe'
    & cl /nologo /MD /W4 /WX /D_CRT_SECURE_NO_WARNINGS /Isrc/include /Isrc/apps tests/basic/text_read_test.c "/Fo$testRoot/" "/Fe$textNative"
    if($LASTEXITCODE -ne 0) { throw 'Native text reader fixture build failed' }
    & $textNative
    if($LASTEXITCODE -ne 0) { throw 'Native text reader fixture failed' }
    foreach($fixture in @('basic','if','flow','flow-io','data','input','functions','conversions','strings','arrays','compare','mutation','strarray','devices')) {
        $defines=@(if($fixture -eq 'devices'){'/DBASIC_DEVICE_TESTS'}elseif($fixture -eq 'compare'){'/DBASIC_COMPARE_TESTS'}elseif($fixture -eq 'mutation'){'/DBASIC_MUTATION_TESTS'}elseif($fixture -eq 'strarray'){'/DBASIC_STRARRAY_TESTS'}elseif($fixture -eq 'arrays'){'/DBASIC_ARRAY_TESTS'}elseif($fixture -eq 'strings'){'/DBASIC_STRING_TESTS'}elseif($fixture -eq 'input'){'/DBASIC_INPUT_TESTS'}elseif($fixture -eq 'functions'){@('/DBASIC_FUNCTION_TESTS','/DBASIC_SUBSTRING_TESTS')}elseif($fixture -eq 'conversions'){'/DBASIC_FUNCTION_TESTS'}elseif($fixture -eq 'if'){'/DBASIC_IF_TESTS'}elseif($fixture -eq 'data'){@('/DBASIC_FLOW_TESTS','/DBASIC_FLOW_IO_TESTS','/DBASIC_DATA_TESTS')}elseif($fixture -eq 'flow-io'){@('/DBASIC_FLOW_TESTS','/DBASIC_FLOW_IO_TESTS')}elseif($fixture -eq 'flow'){'/DBASIC_FLOW_TESTS'})
        $native=Join-Path $testRoot "$fixture-native.exe"
        & cl /nologo /MD /W4 /WX /D_CRT_SECURE_NO_WARNINGS /Isrc/apps/basic /Isrc/apps @defines src/apps/app_random.c src/apps/app_capabilities.c src/apps/basic/basic.c src/apps/basic/basic_line_number.c src/apps/basic/basic_report.c src/apps/basic/basic_prepare.c src/apps/basic/basic_value.c src/apps/basic/basic_io.c src/apps/basic/basic_string.c src/apps/basic/basic_string_store.c src/apps/basic/basic_string_target.c src/apps/basic/basic_string_mail.c src/apps/basic/basic_memory.c src/apps/basic/basic_string_commit.c src/apps/basic/basic_string_execute.c tests/basic/test_basic.c "/Fo$testRoot/" "/Fe$native"
        if($LASTEXITCODE -ne 0) { throw "Native BASIC fixture build failed: $fixture" }
        & $native
        if($LASTEXITCODE -ne 0) { throw "Native BASIC fixtures failed: $fixture" }
    }
    & cl /nologo /MD /O2 /W4 /WX /D_CRT_SECURE_NO_WARNINGS /Iemulator/include tests/basic/guest.c $library "/Fo$testRoot/" "/Fe$testRoot/basic-guest.exe"
    if($LASTEXITCODE -ne 0) { throw 'BASIC guest harness build failed' }
    & (Join-Path $repoRoot 'tests/basic/smoke.ps1') -Executable (Join-Path $testRoot 'basic-guest.exe') -Faults:$Faults -FlowOnly:$FlowOnly -IoOnly:$IoOnly -ArraysOnly:$ArraysOnly -StringsOnly:$StringsOnly -FunctionsOnly:$FunctionsOnly -ConversionsOnly:$ConversionsOnly -Full:$Full -Benchmark:$Benchmark -Machine $Machine
}
