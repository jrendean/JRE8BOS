param([string]$ToolRoot = $(if ($env:JRE8BOS_TOOLROOT) { $env:JRE8BOS_TOOLROOT } else { '' }),
      [ValidateSet('mouse','rx','adapter','tx','recovery')][string[]]$Fixture=@('mouse','rx','adapter','tx','recovery'))
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$testRoot = Join-Path $repoRoot 'output/tests/input'
New-Item -ItemType Directory -Force -Path $testRoot | Out-Null
$compiler = Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command cl65
$simulator = Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command sim65
foreach ($case in $Fixture) {
    $profiles = if ($case -in @('adapter','rx','recovery')) { @(0,1) } else { @(0) }
    foreach ($wheel in $profiles) {
        $objects = @()
        $sources = @("tests/control/${case}_test.c", 'src/firmware/Input/ps2_mouse.c')
        if ($case -ne 'mouse') { $sources += 'src/firmware/Input/ps2_keymap_us.c' }
        foreach ($source in $sources) {
            $object = Join-Path $testRoot ("${case}_${wheel}_" + [IO.Path]::GetFileNameWithoutExtension($source) + '.o')
            & $compiler -t sim65c02 -Os "-DATTINY_MOUSE_WHEEL=$wheel" -Itests/control -Isrc/firmware/Input `
                -c -o $object (Join-Path $repoRoot $source)
            if ($LASTEXITCODE -ne 0) { throw "Input test compilation failed: $source" }
            $objects += $object
        }
        $binary = Join-Path $testRoot "${case}_${wheel}_test"
        & $compiler -t sim65c02 -o $binary @objects
        if ($LASTEXITCODE -ne 0) { throw "Input test link failed: $case/$wheel" }
        if($case -eq 'recovery') {
            foreach($scenario in @('mouse','keyboard','modifiers','protocol','host','reset')) {
                Write-Host "Input recovery: wheel=$wheel scenario=$scenario"
                & $simulator $binary $scenario
                if($LASTEXITCODE -ne 0){throw "Input test failed: $case/$wheel/$scenario"}
            }
        } else {
            & $simulator $binary
            if ($LASTEXITCODE -ne 0) { throw "Input test failed: $case/$wheel" }
        }
    }
}
