param([string]$ToolRoot='')
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$repoRoot=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$work=Join-Path $repoRoot ('output/tests/compiler-paths/'+[guid]::NewGuid().ToString('N'))
$source=Join-Path $work 'source with spaces'
New-Item -ItemType Directory -Force -Path $source | Out-Null
$before=@(Get-ChildItem -LiteralPath $repoRoot -File | Where-Object {$_.Extension -in @('.o','.obj','.0')} | ForEach-Object FullName)
$good=Join-Path $source 'good.c';$bad=Join-Path $source 'bad.c'
[IO.File]::WriteAllText($good,'int main(void) { return 0; }',[Text.Encoding]::ASCII)
[IO.File]::WriteAllText($bad,'#error intentional containment failure',[Text.Encoding]::ASCII)
$compiler=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command cl65
$output=Join-Path $work 'good.bin'
$cwd=(Get-Location).Path
$status=Invoke-Cc65Build -Compiler $compiler -CompilerArguments @('-t','sim65c02','-Os','-D','MARKER=not_a_source.c',$good,'-o',$output) -BaseDirectory $repoRoot
if($status -ne 0 -or !(Test-Path $output)){throw 'Successful contained build failed'}
$status=Invoke-Cc65Build -Compiler $compiler -CompilerArguments @('-t','sim65c02','-Os',$good,$bad,'-o',(Join-Path $work 'failed.bin')) -BaseDirectory $repoRoot
if($status -eq 0){throw 'Deliberate compile failure unexpectedly passed'}
if(!(Test-Path (Join-Path $work 'failed-objects/00-good.c.o'))){throw 'Failed build object was not contained'}
if((Get-Location).Path -ne $cwd){throw 'Compiler leaked its working directory'}
if(@(Get-ChildItem -LiteralPath $source -Filter '*.o').Count){throw 'Source-directory objects leaked'}
$leaked=@(Get-ChildItem -LiteralPath $repoRoot -File | Where-Object {$_.Extension -in @('.o','.obj','.0') -and $_.FullName -notin $before})
if($leaked.Count){throw 'Repository-root objects leaked'}
Write-Host "PASS: successful/failing cc65 builds, spaced paths, retained objects and cwd restoration ($work)"
