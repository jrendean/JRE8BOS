param([string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{''}))
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$root=Join-Path $repoRoot 'output/tests/bitmap-scroll'
New-Item -ItemType Directory -Force -Path $root | Out-Null
$sources=@('tests/basic/scroll_test.c','src/apps/common/app_bitmap_scroll.c','src/apps/common/app_platform_vera_fill.c')
$compiler=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command cl65
$result=Invoke-Cc65Build -Compiler $compiler -CompilerArguments (@('-t','sim65c02','-Os','-Isrc/apps/common')+$sources+@('-o',"$root/scroll-tests")) -BaseDirectory $repoRoot
if($result){throw 'Bitmap scroll fixture build failed'}
& (Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command sim65) "$root/scroll-tests"
if($LASTEXITCODE){throw 'Bitmap scroll fixture failed'}
$startup=Join-Path $root 'start.asm'
$text=(Get-Content 'src/platform/z80/sys/system_image_start.asm' -Raw).Replace('0x83FF','0xEFFF')
[IO.File]::WriteAllText($startup,$text)
$layout=Join-Path $root 'memory.asm'
$text=(Get-Content 'src/platform/z80/app/transient_memory.asm' -Raw) -replace '(?im)^org 0x7800\r?\n',''
$text=$text.Replace('section code_l_sdcc',"section code_l`nsection code_l_sdcc")
[IO.File]::WriteAllText($layout,$text)
$binary=Join-Path $root 'scroll-z80.bin'
& (Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command zcc) +z80 --no-crt -SO3 --opt-code-size -DSCROLL_Z80_TEST -Isrc/apps/common $layout $startup @sources -o $binary -m
if($LASTEXITCODE){throw 'Z80 bitmap scroll build failed'}
$map=Get-Content (Join-Path $root 'scroll-z80.map') -Raw
function Address([string]$symbol) {
    $match=[regex]::Match($map,'(?m)^'+[regex]::Escape($symbol)+'\s*= \$([0-9A-F]+)')
    if(!$match.Success){throw "Missing symbol: $symbol"}
    return [Convert]::ToInt32($match.Groups[1].Value,16)
}
if((Address '__BSS_UNINITIALIZED_head') -gt 0xE000){throw 'Scroll fixture overlaps its test stack'}
$memory=New-Object byte[] 65536
$program=[IO.File]::ReadAllBytes($binary)
[Array]::Copy($program,0,$memory,0x2D00,$program.Length)
$inputFile=Join-Path $root 'input.bin'; $outputFile=Join-Path $root 'output.bin'
[IO.File]::WriteAllBytes($inputFile,$memory)
& (Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command z88dk-ticks) -pc 2d00 -end ((Address '_scroll_test_stop').ToString('X')) -counter 2000000000 -output $outputFile $inputFile | Out-Null
if($LASTEXITCODE){throw 'Z80 bitmap scroll simulation failed'}
$bytes=[IO.File]::ReadAllBytes($outputFile)
$line=[BitConverter]::ToUInt16($bytes,(Address '_scroll_test_failure'))
if($line -or !$bytes[(Address '_scroll_test_finished')]){throw "Z80 bitmap scroll failure at $line or timeout"}
Write-Host 'PASS: Z80 bitmap scroll, both read modes, bounds, fill and cancellation'
