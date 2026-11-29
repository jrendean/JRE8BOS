param([string]$ToolRoot = $(if ($env:JRE8BOS_TOOLROOT) { $env:JRE8BOS_TOOLROOT } else { '' }))
. (Join-Path $PSScriptRoot 'toolchain.ps1')
$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path $PSScriptRoot -Parent
$testRoot = Join-Path $repoRoot 'output/tests/input'
New-Item -ItemType Directory -Force -Path $testRoot | Out-Null
$compiler = Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command cl65
$simulator = Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command sim65
foreach ($fixture in @('mouse','rx','adapter','tx')) {
    $profiles = if ($fixture -eq 'adapter' -or $fixture -eq 'rx') { @(0,1) } else { @(0) }
    foreach ($wheel in $profiles) {
        $objects = @()
        $sources = @("tests/control/${fixture}_test.c", 'src/firmware/Input/ps2_mouse.c')
        if ($fixture -ne 'mouse') { $sources += 'src/firmware/Input/ps2_keymap_us.c' }
        foreach ($source in $sources) {
            $object = Join-Path $testRoot ("${fixture}_${wheel}_" + [IO.Path]::GetFileNameWithoutExtension($source) + '.o')
            & $compiler -t sim65c02 -Os "-DATTINY_MOUSE_WHEEL=$wheel" -Itests/control -Isrc/firmware/Input `
                -c -o $object (Join-Path $repoRoot $source)
            if ($LASTEXITCODE -ne 0) { throw "Input test compilation failed: $source" }
            $objects += $object
        }
        $binary = Join-Path $testRoot "${fixture}_${wheel}_test"
        & $compiler -t sim65c02 -o $binary @objects
        if ($LASTEXITCODE -ne 0) { throw "Input test link failed: $fixture/$wheel" }
        & $simulator $binary
        if ($LASTEXITCODE -ne 0) { throw "Input test failed: $fixture/$wheel" }
    }
}
