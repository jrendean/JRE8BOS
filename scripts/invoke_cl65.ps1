# No param block: preserve native compiler switches verbatim in $args.
$compilerArguments=@($args)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot 'toolchain.ps1')
$compiler=Resolve-ToolchainTool -Tool cc65 -Command cl65
exit (Invoke-Cc65Build -Compiler $compiler -CompilerArguments $compilerArguments -BaseDirectory (Split-Path $PSScriptRoot -Parent))
