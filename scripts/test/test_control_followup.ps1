param([string]$ToolRoot = $(if ($env:JRE8BOS_TOOLROOT) { $env:JRE8BOS_TOOLROOT } else { '' }))
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$testRoot = Join-Path $repoRoot 'output/tests/control-followup'
New-Item -ItemType Directory -Force -Path $testRoot | Out-Null
$compiler = Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command cl65
$simulator = Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command sim65
$zcc = Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command zcc
$ticks = Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command z88dk-ticks
function Address([string]$symbol) {
    $match = [regex]::Match($map,'(?m)^'+[regex]::Escape($symbol)+'\s*= \$([0-9A-F]+)')
    if (!$match.Success) { throw "Missing symbol: $symbol" }
    return [Convert]::ToInt32($match.Groups[1].Value,16)
}
foreach ($command in @('type','hexdump','vera')) {
    $fixture = if ($command -eq 'vera') {'vera_control_test'} else {'output_test'}
    $category=if($command -eq 'type'){'os'}else{'utils'}
    $sources = @("tests/control/$fixture.c", "src/apps/$category/$command.c", 'src/apps/common/app_control.c')
    if ($command -eq 'hexdump') { $sources += 'src/apps/common/app_dump.c' }
    $objects = @()
    foreach ($source in $sources) {
        $object = Join-Path $testRoot ($command + '_' + [IO.Path]::GetFileNameWithoutExtension($source) + '.o')
        & $compiler -t sim65c02 -Os -Isrc/include -Isrc/apps/common -c -o $object (Join-Path $repoRoot $source)
        if ($LASTEXITCODE -ne 0) { throw "Follow-up compile failed: $source" }
        $objects += $object
    }
    $binary = Join-Path $testRoot $command
    & $compiler -t sim65c02 -o $binary @objects
    if ($LASTEXITCODE -ne 0) { throw "Follow-up link failed: $command" }
    $scenarios = if ($command -eq 'type') {0..8} elseif ($command -eq 'vera') {0..4} else {@(0,1,2,3,4,8)}
    foreach ($scenario in $scenarios) {
        & $simulator $binary "$scenario"
        if ($LASTEXITCODE -ne 0) { throw "Follow-up failed: $command/$scenario" }
    }
    $binary = (Join-Path $testRoot "${command}_z80.bin").Replace('\','/')
    & $zcc +z80 --no-crt -SO3 --opt-code-size -D_Z80 -DFOLLOWUP_Z80_TEST -Isrc/include -Isrc/apps/common `
        src/platform/z80/app/transient_memory.asm src/platform/z80/sys/system_image_start.asm @sources -o $binary -m
    if ($LASTEXITCODE -ne 0) { throw "Z80 follow-up compile failed: $command" }
    $map = Get-Content (Join-Path $testRoot "${command}_z80.map") -Raw
    $stop = (Address '_followup_stop').ToString('X')
    $failure = Address '_followup_failure'
    $finished = Address '_followup_finished'
    $program = [IO.File]::ReadAllBytes($binary)
    if ($program.Length -gt 0x4B00 -or (Address '__BSS_UNINITIALIZED_head') -gt 0x7F00) { throw 'Follow-up overlaps BSS/stack' }
    foreach ($scenario in $scenarios) {
        $memory = New-Object byte[] 65536
        [Array]::Copy($program,0,$memory,0x2D00,$program.Length)
        $memory[0xF000] = [byte]$scenario
        $inputFile = Join-Path $testRoot 'input.bin'
        $outputFile = Join-Path $testRoot 'output.bin'
        [IO.File]::WriteAllBytes($inputFile,$memory)
        & $ticks -pc 2d00 -end $stop -counter 30000000 -output $outputFile $inputFile | Out-Null
        if ($LASTEXITCODE -ne 0) { throw "Z80 follow-up simulation failed: $command" }
        $result = [IO.File]::ReadAllBytes($outputFile)
        $line = [BitConverter]::ToUInt16($result,$failure)
        if ($line -ne 0 -or $result[$finished] -ne 1) { throw "Z80 $command/$scenario failed at line $line or timed out" }
    }
    Write-Host "Z80 $command follow-up cleanup passed"
}
