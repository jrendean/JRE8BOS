param(
    [string]$ToolRoot = $(if ($env:JRE8BOS_TOOLROOT) { $env:JRE8BOS_TOOLROOT } else { '' })
)
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$testOutput = Join-Path $repoRoot 'output/tests/psg'
New-Item -ItemType Directory -Force -Path $testOutput | Out-Null
$compiler = Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command cl65
$simulator = Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command sim65
$sources = @('tests/control/psg_test.c', 'src/apps/common/app_vera_psg.c', 'src/apps/common/app_control.c')
$objects = @()
foreach ($source in $sources) {
    $object = Join-Path $testOutput ([IO.Path]::GetFileNameWithoutExtension($source) + '.o')
    & $compiler -t sim65c02 -Os -Isrc/include -Isrc/apps/common -c -o $object $source
    if ($LASTEXITCODE -ne 0) { throw "PSG compilation failed: $source" }
    $objects += $object
}
$binary = Join-Path $testOutput 'psg_test'
& $compiler -t sim65c02 -o $binary @objects
if ($LASTEXITCODE -ne 0) { throw 'PSG test link failed' }
foreach ($mode in 0..16) {
    Write-Host "6502 PSG scenario $mode"
    & $simulator $binary "$mode"
    if ($LASTEXITCODE -ne 0) { throw "6502 PSG scenario $mode failed" }
}
$z80Compiler = Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command zcc
$z80Simulator = Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command z88dk-ticks
$z80Binary = (Join-Path $testOutput 'psg_z80.bin').Replace('\', '/')
& $z80Compiler +z80 --no-crt -SO3 --opt-code-size -D_Z80 -DPSG_Z80_TEST `
    -Isrc/include -Isrc/apps/common src/platform/z80/app/transient_memory.asm `
    src/platform/z80/sys/system_image_start.asm @sources -o $z80Binary -m
if ($LASTEXITCODE -ne 0) { throw 'Z80 PSG test compilation failed' }
$map = Get-Content (Join-Path $testOutput 'psg_z80.map') -Raw
function Get-TestAddress([string]$symbol) {
    $match = [regex]::Match($map, '(?m)^' + [regex]::Escape($symbol) + '\s*= \$([0-9A-F]+)')
    if (!$match.Success) { throw "Missing PSG test symbol: $symbol" }
    return [Convert]::ToInt32($match.Groups[1].Value, 16)
}
$stop = (Get-TestAddress '_psg_test_stop').ToString('X')
$failure = Get-TestAddress '_psg_test_failure'
$finished = Get-TestAddress '_psg_test_finished'
if ((Get-TestAddress '__BSS_UNINITIALIZED_head') -gt 0x7F00) { throw 'PSG test BSS overlaps stack reserve' }
$program = [IO.File]::ReadAllBytes($z80Binary)
if ($program.Length -gt (0x7800 - 0x2D00)) { throw 'PSG test code overlaps BSS' }
foreach ($mode in 0..16) {
    $memory = New-Object byte[] 65536
    [Array]::Copy($program, 0, $memory, 0x2D00, $program.Length)
    $memory[0xF000] = [byte]$mode
    $inputMemory = Join-Path $testOutput 'psg_input.bin'
    $outputMemory = Join-Path $testOutput 'psg_output.bin'
    [IO.File]::WriteAllBytes($inputMemory, $memory)
    & $z80Simulator -pc 2d00 -end $stop -counter 50000000 -output $outputMemory $inputMemory | Out-Null
    if ($LASTEXITCODE -ne 0) { throw "Z80 PSG simulator failed: $mode" }
    $result = [IO.File]::ReadAllBytes($outputMemory)
    $line = [BitConverter]::ToUInt16($result, $failure)
    if ($line -ne 0 -or $result[$finished] -ne 1) { throw "Z80 PSG scenario $mode failed at line $line (or timed out)" }
    Write-Host "Z80 PSG scenario $mode passed"
}
