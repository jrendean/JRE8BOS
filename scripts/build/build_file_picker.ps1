param([Parameter(Mandatory=$true)][ValidateSet('6502','z80')][string]$Machine,
      [string]$OutDir='output',[string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{''}))
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
. (Join-Path $PSScriptRoot '../common/app_overlay_build.ps1')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$outputRoot=if([IO.Path]::IsPathRooted($OutDir)){$OutDir}else{Join-Path $repoRoot $OutDir}
$out=Join-Path $outputRoot $Machine
$work=Join-Path $out 'picker-build'
New-Item -ItemType Directory -Force -Path $work | Out-Null
$syscall=if($Machine -eq '6502'){'src/platform/6502/app/app_syscall.s'}else{'src/platform/z80/app/app_syscall.asm'}
$io=if($Machine -eq 'z80'){@('src/platform/z80/common/io_z80.asm')}else{@()}
Build 'FPICK' (@($syscall,'src/apps/common/app_picker_model.c','src/apps/common/app_picker_ui.c',
    'src/apps/common/app_terminal.c','src/apps/common/app_platform_terminal.c','src/apps/common/app_platform_vera.c')+$io) @('-DAPP_EDITOR_MODELESS') $false

Build 'PCMGAIN' @('src/apps/utils/app_pcm_gain_module.c') @('-DAPP_PCM_CHANNELS=2') $false
