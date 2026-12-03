param([string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{''}))
. (Join-Path $PSScriptRoot 'toolchain.ps1')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot -Parent
$root=Join-Path $repoRoot 'output/tests/psg-effect'
New-Item -ItemType Directory -Force -Path $root | Out-Null
$sources=@('tests/control/psg_effect_test.c','src/apps/app_psg_effect.c','src/apps/app_vera_audio.c')
$compiler=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command cl65
$result=Invoke-Cc65Build -Compiler $compiler -CompilerArguments (@('-t','sim65c02','-Os','-Isrc/apps','-Isrc/include')+$sources+@('-o',"$root/effect-tests")) -BaseDirectory $repoRoot
if($result){throw 'PSG effect fixture build failed'}
& (Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command sim65) "$root/effect-tests"
if($LASTEXITCODE){throw 'PSG effect fixture failed'}
$startup=Join-Path $root 'start.asm'
$text=(Get-Content 'src/platform/z80/sys/system_image_start.asm' -Raw).Replace('0x83FF','0xEFFF')
[IO.File]::WriteAllText($startup,$text)
$layout=Join-Path $root 'memory.asm'
$text=(Get-Content 'src/platform/z80/app/transient_memory.asm' -Raw) -replace '(?im)^org 0x7800\r?\n',''
$text=$text.Replace('section code_l_sdcc',"section code_l`nsection code_l_sdcc")
[IO.File]::WriteAllText($layout,$text)
$binary=Join-Path $root 'effect-z80.bin'
& (Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command zcc) +z80 --no-crt -SO3 --opt-code-size -DEFFECT_Z80_TEST -Isrc/apps -Isrc/include $layout $startup @sources -o $binary -m
if($LASTEXITCODE){throw 'Z80 PSG effect build failed'}
$map=Get-Content (Join-Path $root 'effect-z80.map') -Raw
function Address([string]$symbol) {
    $match=[regex]::Match($map,'(?m)^'+[regex]::Escape($symbol)+'\s*= \$([0-9A-F]+)')
    if(!$match.Success){throw "Missing symbol: $symbol"}
    return [Convert]::ToInt32($match.Groups[1].Value,16)
}
if((Address '__BSS_UNINITIALIZED_head') -gt 0xE000){throw 'Effect fixture overlaps its test stack'}
$memory=New-Object byte[] 65536
$program=[IO.File]::ReadAllBytes($binary)
[Array]::Copy($program,0,$memory,0x2D00,$program.Length)
$inputFile=Join-Path $root 'input.bin'; $outputFile=Join-Path $root 'output.bin'
[IO.File]::WriteAllBytes($inputFile,$memory)
& (Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command z88dk-ticks) -pc 2d00 -end ((Address '_effect_test_stop').ToString('X')) -counter 100000000 -output $outputFile $inputFile | Out-Null
if($LASTEXITCODE){throw 'Z80 PSG effect simulation failed'}
$bytes=[IO.File]::ReadAllBytes($outputFile)
$line=[BitConverter]::ToUInt16($bytes,(Address '_effect_test_failure'))
if($line -or !$bytes[(Address '_effect_test_finished')]){throw "Z80 PSG effect failure at $line or timeout"}
Write-Host 'PASS: Z80 PSG effect, timing, ownership, guards, catch-up and cleanup'
