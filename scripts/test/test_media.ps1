param([string]$ToolRoot = $(if ($env:JRE8BOS_TOOLROOT) { $env:JRE8BOS_TOOLROOT } else { '' }))
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$testRoot = Join-Path $repoRoot 'output/tests/media'
New-Item -ItemType Directory -Force -Path $testRoot | Out-Null
$compiler = Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command cl65
$simulator = Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command sim65
$sources = @('tests/control/media_test.c','src/apps/common/app_input.c','src/apps/common/app_input_state.c','src/apps/common/app_input_actions.c',
    'src/apps/common/app_capabilities.c','src/apps/common/app_frame.c','src/apps/common/app_graphics_session.c',
    'src/apps/common/app_vera_gfx.c','src/apps/common/app_vera_transfer.c','src/apps/common/app_vera_sprite.c','src/apps/common/app_vera_audio.c','src/apps/common/app_control.c','src/apps/common/app_serial_debug.c')
$objects = @()
foreach ($source in $sources) {
    $object = Join-Path $testRoot ([IO.Path]::GetFileNameWithoutExtension($source)+'.o')
    & $compiler -t sim65c02 -Os -D_6502 -Isrc/include -Isrc/apps/common -c -o $object (Join-Path $repoRoot $source)
    if ($LASTEXITCODE -ne 0) { throw "Media compile failed: $source" }
    $objects += $object
}
$binary = Join-Path $testRoot 'media_test'
& $compiler -t sim65c02 -o $binary @objects
if ($LASTEXITCODE -ne 0) { throw 'Media link failed' }
& $simulator $binary
if ($LASTEXITCODE -ne 0) { throw 'Media checks failed' }
foreach ($cpu in @('6502','Z80')) {
    $objects = @()
    foreach ($source in @('tests/control/serial_backend_test.c','src/apps/common/app_platform_serial.c')) {
        $object = Join-Path $testRoot ($cpu+'_'+[IO.Path]::GetFileNameWithoutExtension($source)+'.o')
        & $compiler -t sim65c02 -Os -D "_$cpu" -D '__z88dk_fastcall=' -Isrc/apps/common -c -o $object $source
        if ($LASTEXITCODE -ne 0) { throw "Serial backend compile failed: $cpu" }
        $objects += $object
    }
    $serialBinary = Join-Path $testRoot "serial_$cpu"
    & $compiler -t sim65c02 -o $serialBinary @objects
    if ($LASTEXITCODE -ne 0) { throw "Serial backend link failed: $cpu" }
    & $simulator $serialBinary
    if ($LASTEXITCODE -ne 0) { throw "Serial backend failed: $cpu" }
}
$zcc = Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command zcc
$ticks = Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command z88dk-ticks
$binary = (Join-Path $testRoot 'media_z80.bin').Replace('\','/')
& $zcc +z80 --no-crt -SO3 --opt-code-size -D_Z80 -DMEDIA_Z80_TEST -Isrc/include -Isrc/apps/common `
    src/platform/z80/app/transient_memory.asm src/platform/z80/sys/system_image_start.asm @sources -o $binary -m
if ($LASTEXITCODE -ne 0) { throw 'Z80 media compile failed' }
$map = Get-Content (Join-Path $testRoot 'media_z80.map') -Raw
function Address([string]$symbol) {
    $match = [regex]::Match($map,'(?m)^'+[regex]::Escape($symbol)+'\s*= \$([0-9A-F]+)')
    if (!$match.Success) { throw "Missing symbol: $symbol" }
    return [Convert]::ToInt32($match.Groups[1].Value,16)
}
$program = [IO.File]::ReadAllBytes($binary)
if ($program.Length -gt 0x4B00 -or (Address '__BSS_UNINITIALIZED_head') -gt 0x7F00) { throw 'Media test overlaps BSS/stack' }
$memory = New-Object byte[] 65536
[Array]::Copy($program,0,$memory,0x2D00,$program.Length)
$inputFile = Join-Path $testRoot 'input.bin'
$outputFile = Join-Path $testRoot 'output.bin'
[IO.File]::WriteAllBytes($inputFile,$memory)
$stop = (Address '_media_test_stop').ToString('X')
& $ticks -pc 2d00 -end $stop -counter 30000000 -output $outputFile $inputFile | Out-Null
if ($LASTEXITCODE -ne 0) { throw 'Z80 media simulation failed' }
$result = [IO.File]::ReadAllBytes($outputFile)
$line = [BitConverter]::ToUInt16($result,(Address '_media_test_failure'))
if ($line -ne 0 -or $result[(Address '_media_test_finished')] -ne 1) { throw "Z80 media failure at line $line or timeout" }
Write-Host 'Z80 shared media tests passed'
& (Join-Path $PSScriptRoot 'test_bitmap_text.ps1') -ToolRoot $ToolRoot
& (Join-Path $PSScriptRoot 'test_sprite_load.ps1') -ToolRoot $ToolRoot

& (Join-Path $PSScriptRoot 'test_psg_effect.ps1') -ToolRoot $ToolRoot
