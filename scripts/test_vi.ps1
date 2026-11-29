param([string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{''}),[switch]$Guest)
. (Join-Path $PSScriptRoot 'toolchain.ps1')
$ErrorActionPreference='Stop'
$testRoot=Join-Path (Split-Path $PSScriptRoot -Parent) 'output/tests/vi'
New-Item -ItemType Directory -Force -Path $testRoot | Out-Null
$sources=@('tests/vi/model_test.c','src/apps/vi/vi_model.c','src/apps/app_text_buffer.c')
$compiler=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command cl65
$simulator=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command sim65
& $compiler -t sim65c02 -Os -Isrc/include -Isrc/apps @sources -o "$testRoot/model-test"
if($LASTEXITCODE -ne 0) { throw 'VI model compilation failed' }
& $simulator "$testRoot/model-test"
if($LASTEXITCODE -ne 0) { throw 'VI model tests failed' }
$zcc=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command zcc
$ticks=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command z88dk-ticks
$startup=Join-Path $testRoot 'start.asm'
[IO.File]::WriteAllText($startup,(Get-Content 'src/platform/z80/sys/system_image_start.asm' -Raw).Replace('0x83FF','0xEFFF'))
$layout=Join-Path $testRoot 'memory.asm'
[IO.File]::WriteAllText($layout,((Get-Content 'src/platform/z80/app/transient_memory.asm' -Raw) -replace '(?im)^org 0x7800\r?\n',''))
& $zcc +z80 --no-crt -SO3 --opt-code-size -D_Z80 -Isrc/include -Isrc/apps $layout $startup @sources -bn "$testRoot/model-z80.bin" -m
if($LASTEXITCODE -ne 0) { throw 'Z80 VI model compilation failed' }
$map=Get-Content "$testRoot/model-z80.map" -Raw
function Symbol([string]$name) {
    $match=[regex]::Match($map,'(?m)^'+[regex]::Escape($name)+'\s*= \$([0-9A-F]+)')
    if(!$match.Success) { throw "Missing symbol $name" }; [Convert]::ToInt32($match.Groups[1].Value,16)
}
if((Symbol '__BSS_UNINITIALIZED_head') -gt 0xE000) { throw 'VI model fixture overlaps its stack allowance' }
$memory=New-Object byte[] 65536; $program=[IO.File]::ReadAllBytes("$testRoot/model-z80.bin")
[Array]::Copy($program,0,$memory,0x2D00,$program.Length)
[IO.File]::WriteAllBytes("$testRoot/input.bin",$memory)
& $ticks -pc 2d00 -end (Symbol '_vi_test_stop').ToString('X') -counter 1200000000 -output "$testRoot/output.bin" "$testRoot/input.bin" | Out-Null
if($LASTEXITCODE -ne 0) { throw 'Z80 VI model simulation failed' }
$result=[IO.File]::ReadAllBytes("$testRoot/output.bin")
$line=[BitConverter]::ToUInt16($result,(Symbol '_vi_test_failure'))
if($line -ne 0 -or $result[(Symbol '_vi_test_finished')] -ne 1) { throw "Z80 VI model failure at $line or timeout" }
Write-Host 'PASS: Z80 VI model and storage fixtures'
if($Guest) { & (Join-Path $PSScriptRoot 'test_vi_guest.ps1') }
