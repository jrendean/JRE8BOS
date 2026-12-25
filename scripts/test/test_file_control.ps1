param([string]$ToolRoot = $(if ($env:JRE8BOS_TOOLROOT) { $env:JRE8BOS_TOOLROOT } else { '' }))
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$testOutput=Join-Path $repoRoot 'output/tests/file-control'
New-Item -ItemType Directory -Force $testOutput | Out-Null
$compiler=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command cl65
$simulator=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command sim65
$z80Compiler=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command zcc
$z80Simulator=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command z88dk-ticks
function Get-Z80TestAddress([string]$symbol) {
    $match = [regex]::Match($z80Map, '(?m)^' + [regex]::Escape($symbol) + '\s*= \$([0-9A-F]+)')
    if (!$match.Success) { throw "Missing Z80 test symbol: $symbol" }
    return [Convert]::ToInt32($match.Groups[1].Value, 16)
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
