param([string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{''}))
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$ErrorActionPreference='Stop'
$root=Join-Path (Split-Path (Split-Path $PSScriptRoot -Parent) -Parent) 'output/tests/overlay-read'
New-Item -ItemType Directory -Force -Path $root | Out-Null
$compiler=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command cl65
$simulator=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command sim65
$compileExit=Invoke-Cc65Build -Compiler $compiler -CompilerArguments @('-t','sim65c02','-Os','--static-locals','-D_6502','-DBASIC_CACHE_INPUT','-DAPP_OVERLAY_VERSION=26','-DAPP_OVERLAY_BASIC_MATH','-Isrc/include','-Isrc/apps/common','src/apps/common/app_overlay.c','tests/basic/overlay_read.c','-m',"$root/read.map",'-o',"$root/read-tests") -BaseDirectory (Split-Path (Split-Path $PSScriptRoot -Parent) -Parent)
if($compileExit){throw 'Overlay reader fixture build failed'}
$map=[IO.File]::ReadAllText("$root/read.map")
$start=[regex]::Match($map,'__BSS_RUN__\s+([0-9A-F]{6})')
$size=[regex]::Match($map,'__BSS_SIZE__\s+([0-9A-F]{6})')
if(!$start.Success -or !$size.Success -or [Convert]::ToInt32($start.Groups[1].Value,16)+[Convert]::ToInt32($size.Groups[1].Value,16) -gt 0x4000){throw 'Fixture overlaps overlay scratch/payload'}
& $simulator "$root/read-tests"
if($LASTEXITCODE){throw 'Overlay reader fixture failed'}
$zcc=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command zcc
$ticks=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command z88dk-ticks
& $zcc +z80 --no-crt -SO3 --opt-code-size -D_Z80 -DOVERLAY_Z80_TEST -DBASIC_CACHE_INPUT -DAPP_OVERLAY_VERSION=26 -DAPP_OVERLAY_BASIC_MATH -Isrc/include -Isrc/apps/common src/platform/z80/sys/system_image_memory.asm src/platform/z80/sys/system_image_start.asm src/apps/common/app_overlay.c tests/basic/overlay_read.c -o "$root/read-z80.bin" -m
if($LASTEXITCODE){throw 'Z80 overlay reader fixture build failed'}
$map=[IO.File]::ReadAllText("$root/read-z80.map")
function Address([string]$symbol) {
    $match=[regex]::Match($map,'(?m)^'+[regex]::Escape($symbol)+'\s*= \$([0-9A-F]+)')
    if(!$match.Success){throw "Missing fixture symbol $symbol"}
    return [Convert]::ToInt32($match.Groups[1].Value,16)
}
if((Address '__tail') -ne (Address '__BSS_UNINITIALIZED_head') -or (Address '__tail') -gt 0x4000){throw 'Z80 fixture has misplaced code or overlaps overlay scratch'}
$program=[IO.File]::ReadAllBytes("$root/read-z80.bin")
if($program.Length -gt 0xFD00-0x8400){throw 'Z80 fixture overlaps OS vectors'}
$memory=New-Object byte[] 65536
[Array]::Copy($program,0,$memory,0x8400,$program.Length)
[IO.File]::WriteAllBytes("$root/input.bin",$memory)
& $ticks -pc 8400 -end ((Address '_overlay_test_stop').ToString('X')) -counter 100000000 -output "$root/result.bin" "$root/input.bin" | Out-Null
if($LASTEXITCODE){throw 'Z80 overlay reader simulation failed'}
$memory=[IO.File]::ReadAllBytes("$root/result.bin")
$failure=[BitConverter]::ToUInt16($memory,(Address '_overlay_test_failure'))
if($failure -or $memory[(Address '_overlay_test_finished')] -ne 1){throw "Z80 overlay reader failed at line $failure (or timed out)"}
Write-Output 'PASS: Z80 aligned overlay reads, exact tails, guards, faults and capture checkpoints'
