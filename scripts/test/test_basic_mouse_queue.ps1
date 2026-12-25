param([string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{''}))
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$ErrorActionPreference='Stop'
$compiler=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command cl65
$simulator=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command sim65
$target='output/tests/basic/mouse-queue-tests'
New-Item -ItemType Directory -Force -Path 'output/tests/basic' | Out-Null
$build=Invoke-Cc65Build -Compiler $compiler -CompilerArguments @('-t','sim65c02','-Os','-Isrc/include','-Isrc/apps/common','-Isrc/apps/os/basic','src/apps/os/basic/basic_mouse_queue.c','tests/basic/test_mouse_queue.c','-o',$target)
if($build) { throw 'Mouse queue fixture build failed' }
& $simulator $target
if($LASTEXITCODE) { throw 'Mouse queue fixture failed' }
