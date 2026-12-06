param([Parameter(Mandatory=$true)][ValidateSet('6502','z80')][string]$Machine,
      [string]$OutDir='output',[string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{''}))
. (Join-Path $PSScriptRoot 'toolchain.ps1')
. (Join-Path $PSScriptRoot 'app_overlay_build.ps1')
$ErrorActionPreference='Stop';$repoRoot=Split-Path $PSScriptRoot -Parent
$outputRoot=if([IO.Path]::IsPathRooted($OutDir)){$OutDir}else{Join-Path $repoRoot $OutDir}
$out=Join-Path $outputRoot $Machine;$work=Join-Path $out 'gamecfg-build'
New-Item -ItemType Directory -Force -Path $work | Out-Null
$startup=if($Machine -eq '6502'){'src/platform/6502/app/transient_start.s'}else{'src/platform/z80/app/transient_start.asm'}
$syscall=if($Machine -eq '6502'){'src/platform/6502/app/app_syscall.s'}else{'src/platform/z80/app/app_syscall.asm'}
$ErrorActionPreference='Continue'
Build 'GAMECFG' @($startup,$syscall,'src/apps/gamecfg.c','src/apps/app_game_settings.c',
    'src/apps/app_game_settings_load.c','src/apps/app_game_settings_save.c','src/apps/app_overlay.c') @('-DAPP_OVERLAY_NO_INPUT_CAPTURE') $true 'GAMECFG'

Build-SharedFileWriter
