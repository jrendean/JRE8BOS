param([string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{''}))
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$ErrorActionPreference='Stop'
$testRoot=Join-Path (Split-Path (Split-Path $PSScriptRoot -Parent) -Parent) 'output/tests/basic-media'
New-Item -ItemType Directory -Force -Path $testRoot | Out-Null
$compiler=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command cl65
$simulator=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command sim65
$sources=@('tests/basic/device_test.c','src/apps/os/basic/basic_device.c','src/apps/os/basic/basic_arguments.c',
    'src/apps/os/basic/basic_value.c','src/apps/os/basic/basic_store.c','src/apps/common/app_overlay_cache.c',
    'src/apps/common/app_input_state.c','src/apps/common/app_vera_gfx.c','src/apps/common/app_vera_transfer.c','src/apps/common/app_vera_sprite.c','src/apps/common/app_graphics_session.c',
    'src/apps/common/app_frame.c','src/apps/common/app_vera_audio.c','src/apps/common/app_psg_effect.c','src/apps/common/app_psg_presets.c','src/apps/common/app_bitmap.c','src/apps/common/app_platform_vera_fill.c')
$objects=@()
foreach($source in $sources) {
    $object=Join-Path $testRoot ([IO.Path]::GetFileNameWithoutExtension($source)+'.o')
    & $compiler -t sim65c02 -Os -D_6502 -DBASIC_IO_MODULE -Isrc/include -Isrc/apps/common -c -o $object $source
    if($LASTEXITCODE -ne 0) { throw "BASIC media compilation failed: $source" }
    $objects+=$object
}
$binary=Join-Path $testRoot 'device-test'
& $compiler -t sim65c02 -o $binary @objects
if($LASTEXITCODE -ne 0) { throw 'BASIC media link failed' }
& $simulator $binary
if($LASTEXITCODE -ne 0) { throw 'BASIC media checks failed' }
$zcc=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command zcc
$ticks=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command z88dk-ticks
$binary=(Join-Path $testRoot 'device-z80.bin').Replace('\','/')
$testStartup=Join-Path $testRoot 'device-start.asm'
$startup=(Get-Content 'src/platform/z80/sys/system_image_start.asm' -Raw).Replace('0x83FF','0xEFFF')
[IO.File]::WriteAllText($testStartup,$startup)
& $zcc +z80 --no-crt -SO3 --opt-code-size -D_Z80 -DBASIC_IO_MODULE -DDEVICE_Z80_TEST -Isrc/include -Isrc/apps/common `
    src/platform/z80/app/transient_memory.asm $testStartup @sources -o $binary -m
if($LASTEXITCODE -ne 0) { throw 'Z80 BASIC media compilation failed' }
$map=Get-Content (Join-Path $testRoot 'device-z80.map') -Raw
function Address([string]$symbol) {
    $match=[regex]::Match($map,'(?m)^'+[regex]::Escape($symbol)+'\s*= \$([0-9A-F]+)')
    if(!$match.Success) { throw "Missing symbol: $symbol" }
    return [Convert]::ToInt32($match.Groups[1].Value,16)
}
if((Address '__BSS_UNINITIALIZED_head') -gt 0xE000) { throw 'Device fixture overlaps its private test stack allowance' }
$memory=New-Object byte[] 65536
$program=[IO.File]::ReadAllBytes($binary)
[Array]::Copy($program,0,$memory,0x2D00,$program.Length)
$inputFile=Join-Path $testRoot 'input.bin'; $outputFile=Join-Path $testRoot 'output.bin'
[IO.File]::WriteAllBytes($inputFile,$memory)
$stop=(Address '_device_test_stop').ToString('X')
& $ticks -pc 2d00 -end $stop -counter 500000000 -output $outputFile $inputFile | Out-Null
if($LASTEXITCODE -ne 0) { throw 'Z80 BASIC media simulation failed' }
$result=[IO.File]::ReadAllBytes($outputFile)
$line=[BitConverter]::ToUInt16($result,(Address '_device_test_failure'))
if($line -ne 0 -or $result[(Address '_device_test_finished')] -ne 1) { throw "Z80 BASIC media failure at line $line or timeout" }
Write-Host 'PASS: Z80 BASIC input, graphics, sound, frame bounds and failure cleanup'
