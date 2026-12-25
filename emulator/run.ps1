[CmdletBinding()]
param(
    [ValidateSet('6502','z80')][string]$Machine,
    [string]$Rom,
    [string]$SdImage,
    [string]$Settings,
    [UInt64]$CpuHz=0,
    [switch]$Turbo,
    [switch]$Build
)
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot -Parent
& (Join-Path $repoRoot 'scripts/build/update_emulator_sd.ps1')
$executable=Join-Path $repoRoot 'output/emulator/msvc/jre8emu-desktop.exe'
if($Build -or !(Test-Path -LiteralPath $executable)) { & (Join-Path $PSScriptRoot 'build.ps1') }
$arguments=@()
if($Machine) { $arguments+=@('--machine',$Machine) }
if($Rom) { $arguments+=@('--rom',(Resolve-Path -LiteralPath $Rom).Path) }
if($SdImage) { $arguments+=@('--sd-image',(Resolve-Path -LiteralPath $SdImage).Path) }
if($Settings) { $arguments+=@('--settings',$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Settings)) }
if($CpuHz) { $arguments+=@('--cpu-hz',"$CpuHz") }
if($Turbo) { $arguments+='--turbo' }
& $executable @arguments
