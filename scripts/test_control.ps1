param(
    [string]$ToolRoot = $(if ($env:JRE8BOS_TOOLROOT) { $env:JRE8BOS_TOOLROOT } else { '' })
)

. (Join-Path $PSScriptRoot 'toolchain.ps1')
$ErrorActionPreference = 'Stop'
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name serial-escape -Sources @('tests/control/serial_escape_test.c','src/sys/sys_input.c') -SymbolPrefix escape_test -Z80Define ESCAPE_Z80_TEST -ToolRoot $ToolRoot
& (Join-Path $PSScriptRoot 'test_resource.ps1') -ToolRoot $ToolRoot
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name bench-wide -Sources @('tests/control/bench_test.c','src/apps/common/app_decimal.c') -SymbolPrefix bench_test -Z80Define BENCH_Z80_TEST -ToolRoot $ToolRoot
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name overlay-crc -Sources @('tests/control/overlay_crc_test.c') -SymbolPrefix crc_test -Z80Define CRC_Z80_TEST -ToolRoot $ToolRoot
& (Join-Path $PSScriptRoot 'test_vera_assets.ps1')
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name audit-utilities -Sources @('tests/control/utility_test.c','src/sys/sys_parse.c','src/sys/sys_string.c') -SymbolPrefix utility_test -Z80Define UTILITY_Z80_TEST -ToolRoot $ToolRoot
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name audit-decimal -Sources @('tests/control/decimal_test.c','src/apps/common/app_decimal.c','src/apps/common/app_decimal_field.c') -SymbolPrefix decimal_test -Z80Define DECIMAL_Z80_TEST -ToolRoot $ToolRoot
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name audit-paths -Sources @('tests/control/path_test.c','src/sys/sys_path.c') -SymbolPrefix path_test -Z80Define PATH_Z80_TEST -ToolRoot $ToolRoot
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name audit-i2c -Sources @('tests/control/i2c_test.c','src/drivers/i2c.c') -SymbolPrefix i2c_test -Z80Define I2C_Z80_TEST -ToolRoot $ToolRoot
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name audit-dump -Sources @('tests/control/dump_test.c','src/apps/common/app_dump.c') -SymbolPrefix dump_test -Z80Define DUMP_Z80_TEST -ToolRoot $ToolRoot
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name audit-bank-diagnostic -Sources @('tests/control/bank_diagnostic_test.c') -SymbolPrefix bank_diagnostic -Z80Define BANK_DIAGNOSTIC_Z80_TEST -ToolRoot $ToolRoot
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name audit-date-parse -Sources @('tests/control/date_parse_test.c') -SymbolPrefix date_parse -Z80Define DATE_PARSE_Z80_TEST -ToolRoot $ToolRoot
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name audit-i2c-diagnostic -Sources @('tests/control/i2c_diagnostic_test.c') -SymbolPrefix i2c_diagnostic -Z80Define I2C_DIAGNOSTIC_Z80_TEST -ToolRoot $ToolRoot
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name audit-debug-hex -Sources @('tests/control/debug_hex_test.c','src/sys/sys_parse.c') -SymbolPrefix debug_hex -Z80Define DEBUG_HEX_Z80_TEST -ToolRoot $ToolRoot
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name audit-file-path -Sources @('tests/control/file_path_test.c','src/apps/common/app_file_path.c') -SymbolPrefix file_path -Z80Define FILE_PATH_Z80_TEST -ToolRoot $ToolRoot
& (Join-Path $PSScriptRoot 'test_control_followup.ps1') -ToolRoot $ToolRoot
$repoRoot = Split-Path $PSScriptRoot -Parent
$testOutput = Join-Path $repoRoot 'output/tests/control'
New-Item -ItemType Directory -Force -Path $testOutput | Out-Null
$compiler = Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command cl65
$simulator = Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command sim65
$codeCompiler = Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command cc65
$testSources = @('tests/control/control_test.c', 'src/sys/sys_input.c',
    'src/apps/common/app_control.c', 'src/apps/common/app_resource.c', 'src/apps/common/app_resource_single.c', 'src/apps/common/app_vera_gfx.c','src/apps/common/app_vera_transfer.c','src/apps/common/app_vera_sprite.c', 'src/apps/common/app_vera_assets.c')
$testObjects = @()
foreach ($source in $testSources) {
    $objectPath = Join-Path $testOutput (([IO.Path]::GetFileNameWithoutExtension($source)) + '.o')
    & $compiler -t sim65c02 -Os -I (Join-Path $repoRoot 'src/include') `
        -I (Join-Path $repoRoot 'src/apps/common') -c -o $objectPath (Join-Path $repoRoot $source)
    if ($LASTEXITCODE -ne 0) { throw "Control test compilation failed: $source" }
    $testObjects += $objectPath
}

# C-level fakes cannot expose CPU dummy bus cycles. Audit the real 6502 backend
# output too, and link that exact generated code into an address/value test.
foreach ($backend in @('app_platform_vera', 'app_platform_block')) {
    $assemblyPath = Join-Path $testOutput ($backend + '_mmio.s')
    & $codeCompiler --cpu 65C02 -Os -D _6502 -I (Join-Path $repoRoot 'src/include') `
        -I (Join-Path $repoRoot 'src/apps/common') -o $assemblyPath (Join-Path $repoRoot "src/apps/common/$backend.c")
    if ($LASTEXITCODE -ne 0) { throw "MMIO assembly generation failed: $backend" }
    $assemblyText = Get-Content -LiteralPath $assemblyPath -Raw
    if ($assemblyText -match '(?im)\b(?:sta|stx|sty|stz)\s+\$FE[0-9A-F]{2}\s*,\s*[xy]') {
        throw "Indexed I/O store generated in $backend; VERA ports have read side effects"
    }
    $writeSymbol = if ($backend -eq 'app_platform_vera') { '_app_platform_vera_write_reg' } else { '_platform_vera_write_reg' }
    $writeBody = [regex]::Match($assemblyText, '(?s)\.proc\s+' + $writeSymbol + ':.*?\.endproc').Value
    if ($writeBody -notmatch '(?im)^\s*sta\s+\([a-z0-9_]+\)\s*$') {
        throw "Unindexed indirect MMIO store missing in $backend; review generated code"
    }
    $backendObject = Join-Path $testOutput ($backend + '_mmio.o')
    & $compiler -t sim65c02 -c -o $backendObject $assemblyPath
    if ($LASTEXITCODE -ne 0) { throw "MMIO assembly failed: $backend" }
    $probeObject = Join-Path $testOutput ($backend + '_probe.o')
    $probeDefinitions = if ($backend -eq 'app_platform_block') { @('-D', 'TEST_BLOCK') } else { @() }
    & $compiler -t sim65c02 -Os @probeDefinitions -I (Join-Path $repoRoot 'src/include') `
        -I (Join-Path $repoRoot 'src/apps/common') -c -o $probeObject (Join-Path $repoRoot 'tests/control/mmio_vera_test.c')
    if ($LASTEXITCODE -ne 0) { throw "MMIO probe compilation failed: $backend" }
    $probeBinary = Join-Path $testOutput ($backend + '_probe')
    & $compiler -t sim65c02 -o $probeBinary $probeObject $backendObject
    if ($LASTEXITCODE -ne 0) { throw "MMIO probe link failed: $backend" }
    & $simulator $probeBinary
    if ($LASTEXITCODE -ne 0) { throw "MMIO address/value test failed: $backend" }
    Write-Host "Unindexed MMIO code-generation check passed: $backend"
}
$testBinary = Join-Path $testOutput 'control_test'
& $compiler -t sim65c02 -o $testBinary @testObjects
if ($LASTEXITCODE -ne 0) { throw 'Control test link failed' }
foreach ($scenario in @('routing', 'resource', 'upload', 'complete', 'catalog-full', 'display', 'display-stalled')) {
    Write-Host "Control scenario: $scenario"
    & $simulator $testBinary $scenario
    if ($LASTEXITCODE -ne 0) { throw "Control test failed: $scenario" }
}

foreach ($cpu in @('6502', 'Z80')) {
    $markerObjects = @()
    foreach ($source in @('tests/control/bench_marker_test.c', 'src/apps/common/app_platform_bench.c')) {
        $objectPath = Join-Path $testOutput (([IO.Path]::GetFileNameWithoutExtension($source)) + "_$cpu.o")
        & $compiler -t sim65c02 -Os -D "_$cpu" -D '__z88dk_fastcall=' `
            -I (Join-Path $repoRoot 'src/include') -c -o $objectPath (Join-Path $repoRoot $source)
        if ($LASTEXITCODE -ne 0) { throw "Marker test compilation failed: $source ($cpu)" }
        $markerObjects += $objectPath
    }
    $markerBinary = Join-Path $testOutput "marker_$cpu"
    & $compiler -t sim65c02 -o $markerBinary @markerObjects
    if ($LASTEXITCODE -ne 0) { throw "Marker test link failed: $cpu" }
    & $simulator $markerBinary
    if ($LASTEXITCODE -ne 0) { throw "Marker test failed: $cpu" }
}

$gameObjects = @()
foreach ($source in @('tests/control/game_test.c', 'src/apps/games/game.c','src/apps/common/app_sprite_load.c',
    'src/apps/common/app_input.c', 'src/apps/common/app_input_state.c','src/apps/common/app_input_actions.c', 'src/apps/common/app_capabilities.c',
    'src/apps/common/app_graphics_session.c', 'src/apps/common/app_vera_audio.c', 'src/apps/common/app_frame.c',
    'src/apps/common/app_control.c', 'src/apps/common/app_vera_gfx.c','src/apps/common/app_vera_transfer.c','src/apps/common/app_vera_sprite.c')) {
    $objectPath = Join-Path $testOutput ('game_' + [IO.Path]::GetFileNameWithoutExtension($source) + '.o')
    & $compiler -t sim65c02 -Os -D_6502 -I (Join-Path $repoRoot 'src/include') `
        -I (Join-Path $repoRoot 'src/apps/common') -c -o $objectPath (Join-Path $repoRoot $source)
    if ($LASTEXITCODE -ne 0) { throw "Game test compilation failed: $source" }
    $gameObjects += $objectPath
}
$gameBinary = Join-Path $testOutput 'game_test'
& $compiler -t sim65c02 -o $gameBinary @gameObjects
if ($LASTEXITCODE -ne 0) { throw 'Game test link failed' }
foreach ($scenario in @('q', 'ctrl-c', 'loading', 'relative', 'read-error', 'short-file',
    'verify', 'movement', 'mismatch', 'mode-mismatch', 'sprite-mismatch', 'flood',
    'counter-mismatch', 'address-mismatch', 'read-counter-stall', 'field-bit', 'video-mismatch',
    'mouse', 'wheel', 'held-key', 'input-loss', 'wrong-device', 'pointer-bounds',
    'short-tap', 'wait-mouse', 'wait-abort', 'wait-timeout', 'slow-mouse')) {
    Write-Host "Game scenario: $scenario"
    & $simulator $gameBinary $scenario
    if ($LASTEXITCODE -ne 0) { throw "Game test failed: $scenario" }
}

# Exercise production Z80 C and fastcall packing against the modeled VERA.
$z80Compiler = Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command zcc
$z80Simulator = Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command z88dk-ticks
$z80Binary = (Join-Path $testOutput 'game_z80.bin').Replace('\', '/')
& $z80Compiler +z80 --no-crt -SO3 --opt-code-size -D_Z80 -DGAME_Z80_TEST `
    -Isrc/include -Isrc/apps/common `
    src/platform/z80/app/transient_memory.asm src/platform/z80/sys/system_image_start.asm `
    tests/control/game_test.c src/apps/games/game.c src/apps/common/app_sprite_load.c src/apps/common/app_vera_gfx.c src/apps/common/app_vera_transfer.c src/apps/common/app_vera_sprite.c `
    src/apps/common/app_input.c src/apps/common/app_input_state.c src/apps/common/app_input_actions.c src/apps/common/app_capabilities.c `
    src/apps/common/app_graphics_session.c src/apps/common/app_vera_audio.c src/apps/common/app_frame.c `
    src/apps/common/app_control.c src/apps/common/app_platform_vera.c `
    -o $z80Binary -m
if ($LASTEXITCODE -ne 0) { throw 'Z80 game test compilation failed' }
$z80Map = Get-Content (Join-Path $testOutput 'game_z80.map') -Raw
function Get-Z80TestAddress([string]$symbol) {
    $match = [regex]::Match($z80Map, '(?m)^' + [regex]::Escape($symbol) + '\s*= \$([0-9A-F]+)')
    if (!$match.Success) { throw "Missing Z80 test symbol: $symbol" }
    return [Convert]::ToInt32($match.Groups[1].Value, 16)
}
$stopAddress = (Get-Z80TestAddress '_game_test_stop').ToString('X')
$failureAddress = Get-Z80TestAddress '_game_test_failure'
$finishedAddress = Get-Z80TestAddress '_game_test_finished'
$program = [IO.File]::ReadAllBytes($z80Binary)
foreach ($scenario in 0..27) {
    $memory = New-Object byte[] 65536
    [Array]::Copy($program, 0, $memory, 0x2D00, $program.Length)
    $memory[0xF000] = [byte]$scenario
    $inputMemory = Join-Path $testOutput 'game_z80_input.bin'
    $outputMemory = Join-Path $testOutput 'game_z80_output.bin'
    [IO.File]::WriteAllBytes($inputMemory, $memory)
    # Explicit-address verification measured ~342M modeled cycles. Keep a
    # bounded allowance above that; the VERA model itself adds substantial cost.
    & $z80Simulator -pc 2d00 -end $stopAddress -counter 600000000 -output $outputMemory $inputMemory | Out-Null
    if ($LASTEXITCODE -ne 0) { throw "Z80 simulator failed: $scenario" }
    $resultMemory = [IO.File]::ReadAllBytes($outputMemory)
    $failureLine = [BitConverter]::ToUInt16($resultMemory, $failureAddress)
    if ($failureLine -ne 0 -or $resultMemory[$finishedAddress] -ne 1) {
        throw "Z80 game scenario $scenario failed at line $failureLine (or timed out)"
    }
    Write-Host "Z80 game scenario $scenario passed"
}

foreach ($command in @('copy', 'move')) {
    $definitions = @(if ($command -eq 'move') { '-DTEST_MOVE' })
    $sources = @('tests/control/file_control_test.c', "src/apps/os/$command.c", 'src/apps/common/app_control.c')
    $objects = @()
    foreach ($source in $sources) {
        $object = Join-Path $testOutput ($command + '_' + [IO.Path]::GetFileNameWithoutExtension($source) + '.o')
        & $compiler -t sim65c02 -Os @definitions -Isrc/include -Isrc/apps/common -c -o $object $source
        if ($LASTEXITCODE -ne 0) { throw "File control compilation failed: $source" }
        $objects += $object
    }
    $binary = Join-Path $testOutput ($command + '_control')
    & $compiler -t sim65c02 -o $binary @objects
    if ($LASTEXITCODE -ne 0) { throw "File control link failed: $command" }
    foreach ($scenario in 0..12) {
        Write-Host "6502 $command boundary scenario $scenario"
        & $simulator $binary "$scenario"
        if ($LASTEXITCODE -ne 0) { throw "6502 $command scenario $scenario failed" }
    }
    $z80Binary = (Join-Path $testOutput ($command + '_control_z80.bin')).Replace('\', '/')
    & $z80Compiler +z80 --no-crt -SO3 --opt-code-size -D_Z80 -DFILE_Z80_TEST @definitions `
        -Isrc/include -Isrc/apps/common src/platform/z80/app/transient_memory.asm `
        src/platform/z80/sys/system_image_start.asm @sources -o $z80Binary -m
    if ($LASTEXITCODE -ne 0) { throw "Z80 $command compilation failed" }
    $z80Map = Get-Content (Join-Path $testOutput ($command + '_control_z80.map')) -Raw
    $stopAddress = (Get-Z80TestAddress '_file_test_stop').ToString('X')
    $failureAddress = Get-Z80TestAddress '_file_test_failure'
    $finishedAddress = Get-Z80TestAddress '_file_test_finished'
    if ((Get-Z80TestAddress '__BSS_UNINITIALIZED_head') -gt 0x7F00) { throw 'File control test BSS overlaps stack' }
    $program = [IO.File]::ReadAllBytes($z80Binary)
    if ($program.Length -gt (0x7800 - 0x2D00)) { throw 'File control test code overlaps BSS' }
    foreach ($scenario in 0..12) {
        $memory = New-Object byte[] 65536
        [Array]::Copy($program, 0, $memory, 0x2D00, $program.Length)
        $memory[0xF000] = [byte]$scenario
        $inputMemory = Join-Path $testOutput ($command + '_input.bin')
        $outputMemory = Join-Path $testOutput ($command + '_output.bin')
        [IO.File]::WriteAllBytes($inputMemory, $memory)
        & $z80Simulator -pc 2d00 -end $stopAddress -counter 20000000 -output $outputMemory $inputMemory | Out-Null
        if ($LASTEXITCODE -ne 0) { throw "Z80 $command simulation failed" }
        $resultMemory = [IO.File]::ReadAllBytes($outputMemory)
        $failureLine = [BitConverter]::ToUInt16($resultMemory, $failureAddress)
        if ($failureLine -ne 0 -or $resultMemory[$finishedAddress] -ne 1) {
            throw "Z80 $command scenario $scenario failed at line $failureLine (or timed out)"
        }
        Write-Host "Z80 $command boundary scenario $scenario passed"
    }
}

& (Join-Path $PSScriptRoot 'test_z80_startup.ps1') -ToolRoot $ToolRoot
