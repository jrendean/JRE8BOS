# No param block: preserve native compiler switches verbatim in $args.
$compilerArguments=@($args)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$compiler=Resolve-ToolchainTool -Tool cc65 -Command cl65
exit (Invoke-Cc65Build -Compiler $compiler -CompilerArguments $compilerArguments -BaseDirectory (Split-Path (Split-Path $PSScriptRoot -Parent) -Parent))
