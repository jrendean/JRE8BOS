param([string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{''}),[switch]$Guest,[switch]$Faults,[switch]$FlowOnly,[switch]$IoOnly,[switch]$ArraysOnly,[switch]$StringsOnly,[switch]$FunctionsOnly,[switch]$ConversionsOnly,[switch]$Full,[switch]$Benchmark,[ValidateSet('6502','z80')][string[]]$Machine=@('6502','z80'))
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$testRoot=Join-Path $repoRoot 'output/tests/basic'
New-Item -ItemType Directory -Force -Path $testRoot | Out-Null
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name basic-frontend-input -Sources @('tests/basic/frontend_input.c','src/apps/common/app_input_state.c') -SourcesZ80 @('src/apps/os/basic/basic_mouse_queue.c') -SymbolPrefix frontend_input -Z80Define FRONTEND_INPUT_Z80 -ToolRoot $ToolRoot
& (Join-Path $PSScriptRoot 'test_basic_mouse_queue.ps1') -ToolRoot $ToolRoot
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name basic-module-restore -Sources @('tests/basic/frontend_input.c','src/apps/common/app_input_state.c') -SourcesZ80 @('src/apps/os/basic/basic_mouse_queue.c') -SymbolPrefix frontend_input -Z80Define FRONTEND_INPUT_Z80 -Definitions @('FRONTEND_MODULE_TEST') -Z80LoadAddress 0x8400 -ToolRoot $ToolRoot
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name basic-input-kind -Sources @('tests/basic/input_kind.c','src/apps/os/basic/basic_value.c') -SymbolPrefix input_kind -Z80Define INPUT_KIND_Z80_TEST -Definitions @('BASIC_ENGINE') -ToolRoot $ToolRoot
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name basic-real -Sources @('tests/basic/real.c','src/apps/os/basic/basic_real.c','src/apps/os/basic/basic_real_print.c') -Sources6502 @('src/platform/6502/app/basic_real.s') -SymbolPrefix real -Z80Define BASIC_REAL_Z80_TEST -ToolRoot $ToolRoot
$compiler=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command cl65
$objects=@()
# The simulator uses a 384-byte program pool. Capacity and cancellation
# probes scale with this fixture. Guest tests cover full-size bank objects.
# Use the guest's register declarations in the 64 KiB simulator image. The
# guest splits this code across overlays and the host links it together.
foreach($source in @('src/apps/common/app_random.c','src/apps/common/app_capabilities.c','src/apps/os/basic/basic.c','src/apps/os/basic/basic_line_number.c','src/apps/os/basic/basic_report.c','src/apps/os/basic/basic_prepare.c','src/apps/os/basic/basic_value.c','src/apps/os/basic/basic_io.c','src/apps/os/basic/basic_string.c','src/apps/os/basic/basic_string_store.c','src/apps/os/basic/basic_string_target.c','src/apps/os/basic/basic_string_mail.c','src/apps/os/basic/basic_memory.c','src/apps/os/basic/basic_string_commit.c','src/apps/os/basic/basic_string_execute.c')) {
    $object=Join-Path $testRoot ([IO.Path]::GetFileNameWithoutExtension($source)+'.o')
    & $compiler -t sim65c02 -Ors -DBASIC_PROGRAM_BYTES=384 -DBASIC_STRING_BYTES=13981 -Isrc/apps/os/basic -Isrc/apps/common -c -o $object $source
    if($LASTEXITCODE -ne 0) { throw "BASIC compilation failed: $source" }
    $objects+=$object
}
foreach($fixture in @('basic','if','flow','while','flow-io','data','input','functions','conversions','strings','arrays','compare','mutation','strarray','devices')) {
    $defines=@(if($fixture -eq 'devices'){'-DBASIC_DEVICE_TESTS'}elseif($fixture -eq 'compare'){'-DBASIC_COMPARE_TESTS'}elseif($fixture -eq 'mutation'){'-DBASIC_MUTATION_TESTS'}elseif($fixture -eq 'strarray'){'-DBASIC_STRARRAY_TESTS'}elseif($fixture -eq 'arrays'){'-DBASIC_ARRAY_TESTS'}elseif($fixture -eq 'strings'){'-DBASIC_STRING_TESTS'}elseif($fixture -eq 'input'){'-DBASIC_INPUT_TESTS'}elseif($fixture -eq 'functions'){@('-DBASIC_FUNCTION_TESTS','-DBASIC_SUBSTRING_TESTS')}elseif($fixture -eq 'conversions'){'-DBASIC_FUNCTION_TESTS'}elseif($fixture -eq 'if'){'-DBASIC_IF_TESTS'}elseif($fixture -eq 'data'){@('-DBASIC_FLOW_TESTS','-DBASIC_FLOW_IO_TESTS','-DBASIC_DATA_TESTS')}elseif($fixture -eq 'while'){@('-DBASIC_FLOW_TESTS','-DBASIC_WHILE_TESTS')}elseif($fixture -eq 'flow-io'){@('-DBASIC_FLOW_TESTS','-DBASIC_FLOW_IO_TESTS')}elseif($fixture -eq 'flow'){'-DBASIC_FLOW_TESTS'})
    $fixtureObject=Join-Path $testRoot "$fixture-fixture.o"
    & $compiler -t sim65c02 -Ors -DBASIC_PROGRAM_BYTES=384 -DBASIC_STRING_BYTES=13981 -Isrc/apps/os/basic -Isrc/apps/common @defines -c -o $fixtureObject tests/basic/test_basic.c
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
$filesBuild=Invoke-Cc65Build -Compiler $compiler -CompilerArguments @('-t','sim65c02','-Os','-Isrc/include','-Isrc/apps/common','tests/basic/files_test.c','-o',$filesFixture) -BaseDirectory $repoRoot
if($filesBuild -ne 0) { throw 'BASIC FILES fixture build failed' }
& (Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command sim65) $filesFixture
if($LASTEXITCODE -ne 0) { throw 'BASIC FILES fixture failed' }
$textFixture=Join-Path $testRoot 'text-read-tests'
$randomFixture=Join-Path $testRoot 'random-tests'
$randomBuild=Invoke-Cc65Build -Compiler $compiler -CompilerArguments @('-t','sim65c02','-Os','-Isrc/apps/common','src/apps/common/app_random.c','tests/basic/random_test.c','-o',$randomFixture) -BaseDirectory $repoRoot
if($randomBuild -ne 0) { throw 'Shared random fixture build failed' }
& (Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command sim65) $randomFixture
if($LASTEXITCODE -ne 0) { throw 'Shared random fixture failed' }
$textBuild=Invoke-Cc65Build -Compiler $compiler -CompilerArguments @('-t','sim65c02','-Os','-Isrc/include','-Isrc/apps/common','tests/basic/text_read_test.c','-o',$textFixture) -BaseDirectory $repoRoot
if($textBuild -ne 0) { throw 'Shared text reader fixture build failed' }
& (Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command sim65) $textFixture
if($LASTEXITCODE -ne 0) { throw 'Shared text reader fixture failed' }
if($Guest) {
    & (Join-Path $PSScriptRoot '../build/build_bank_probe.ps1') -Machine $Machine -ToolRoot $ToolRoot
    $library=Join-Path $repoRoot 'output/emulator/msvc/jre8emu_core.lib'
    if(!(Test-Path -LiteralPath $library)) { throw 'Guest acceptance needs the emulator core library. Run make emulator first; see tests/basic/README.md.' }

    Enter-HostCompilerEnvironment
    $filesNative=Join-Path $testRoot 'files-native.exe'
    & cl /nologo /MD /W4 /WX /D_CRT_SECURE_NO_WARNINGS /Isrc/include /Isrc/apps/common tests/basic/files_test.c "/Fo$testRoot/" "/Fe$filesNative"
    if($LASTEXITCODE -ne 0) { throw 'Native BASIC FILES fixture build failed' }
    & $filesNative
    if($LASTEXITCODE -ne 0) { throw 'Native BASIC FILES fixture failed' }
    $randomNative=Join-Path $testRoot 'random-native.exe'
    & cl /nologo /MD /W4 /WX /D_CRT_SECURE_NO_WARNINGS /Isrc/apps/common src/apps/common/app_random.c tests/basic/random_test.c "/Fo$testRoot/" "/Fe$randomNative"
    if($LASTEXITCODE -ne 0) { throw 'Native random fixture build failed' }
    & $randomNative
    if($LASTEXITCODE -ne 0) { throw 'Native random fixture failed' }
    $textNative=Join-Path $testRoot 'text-read-native.exe'
    & cl /nologo /MD /W4 /WX /D_CRT_SECURE_NO_WARNINGS /Isrc/include /Isrc/apps/common tests/basic/text_read_test.c "/Fo$testRoot/" "/Fe$textNative"
    if($LASTEXITCODE -ne 0) { throw 'Native text reader fixture build failed' }
    & $textNative
    if($LASTEXITCODE -ne 0) { throw 'Native text reader fixture failed' }
    foreach($fixture in @('basic','if','flow','while','flow-io','data','input','functions','conversions','strings','arrays','compare','mutation','strarray','devices')) {
        $defines=@(if($fixture -eq 'devices'){'/DBASIC_DEVICE_TESTS'}elseif($fixture -eq 'compare'){'/DBASIC_COMPARE_TESTS'}elseif($fixture -eq 'mutation'){'/DBASIC_MUTATION_TESTS'}elseif($fixture -eq 'strarray'){'/DBASIC_STRARRAY_TESTS'}elseif($fixture -eq 'arrays'){'/DBASIC_ARRAY_TESTS'}elseif($fixture -eq 'strings'){'/DBASIC_STRING_TESTS'}elseif($fixture -eq 'input'){'/DBASIC_INPUT_TESTS'}elseif($fixture -eq 'functions'){@('/DBASIC_FUNCTION_TESTS','/DBASIC_SUBSTRING_TESTS')}elseif($fixture -eq 'conversions'){'/DBASIC_FUNCTION_TESTS'}elseif($fixture -eq 'if'){'/DBASIC_IF_TESTS'}elseif($fixture -eq 'data'){@('/DBASIC_FLOW_TESTS','/DBASIC_FLOW_IO_TESTS','/DBASIC_DATA_TESTS')}elseif($fixture -eq 'while'){@('-DBASIC_FLOW_TESTS','-DBASIC_WHILE_TESTS')}elseif($fixture -eq 'flow-io'){@('/DBASIC_FLOW_TESTS','/DBASIC_FLOW_IO_TESTS')}elseif($fixture -eq 'flow'){'/DBASIC_FLOW_TESTS'})
        $native=Join-Path $testRoot "$fixture-native.exe"
        & cl /nologo /MD /W4 /WX /D_CRT_SECURE_NO_WARNINGS /Isrc/apps/os/basic /Isrc/apps/common @defines src/apps/common/app_random.c src/apps/common/app_capabilities.c src/apps/os/basic/basic.c src/apps/os/basic/basic_line_number.c src/apps/os/basic/basic_report.c src/apps/os/basic/basic_prepare.c src/apps/os/basic/basic_value.c src/apps/os/basic/basic_io.c src/apps/os/basic/basic_string.c src/apps/os/basic/basic_string_store.c src/apps/os/basic/basic_string_target.c src/apps/os/basic/basic_string_mail.c src/apps/os/basic/basic_memory.c src/apps/os/basic/basic_string_commit.c src/apps/os/basic/basic_string_execute.c tests/basic/test_basic.c "/Fo$testRoot/" "/Fe$native"
        if($LASTEXITCODE -ne 0) { throw "Native BASIC fixture build failed: $fixture" }
        & $native
        if($LASTEXITCODE -ne 0) { throw "Native BASIC fixtures failed: $fixture" }
    }
    $null=Build-HostGuestHarness -Destination "$testRoot/basic-guest.exe"
    & (Join-Path $repoRoot 'tests/basic/smoke.ps1') -Executable (Join-Path $testRoot 'basic-guest.exe') -Faults:$Faults -FlowOnly:$FlowOnly -IoOnly:$IoOnly -ArraysOnly:$ArraysOnly -StringsOnly:$StringsOnly -FunctionsOnly:$FunctionsOnly -ConversionsOnly:$ConversionsOnly -Full:$Full -Benchmark:$Benchmark -Machine $Machine
}
