param([Parameter(Mandatory=$true)][ValidateSet('6502','z80')][string]$Machine,
      [string]$OutDir='output',[string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{''}))
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
. (Join-Path $PSScriptRoot '../common/app_overlay_build.ps1')
$ErrorActionPreference='Stop';$repoRoot=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$outputRoot=if([IO.Path]::IsPathRooted($OutDir)){$OutDir}else{Join-Path $repoRoot $OutDir}
$out=Join-Path $outputRoot $Machine;$work=Join-Path $out 'gamecfg-build'
New-Item -ItemType Directory -Force -Path $work | Out-Null
$startup=if($Machine -eq '6502'){'src/platform/6502/app/transient_start.s'}else{'src/platform/z80/app/transient_start.asm'}
$syscall=if($Machine -eq '6502'){'src/platform/6502/app/app_syscall.s'}else{'src/platform/z80/app/app_syscall.asm'}
& (Join-Path $PSScriptRoot 'generate_game_settings.ps1') -OutDir $outputRoot
$ErrorActionPreference='Continue'
Build 'GAMECFG' @($syscall,'src/apps/utils/gamecfg_engine.c','src/apps/common/app_game_settings.c',
    'src/apps/common/app_settings_packet.c','src/apps/common/app_settings_encode.c','src/apps/common/app_settings_value.c',
    'src/apps/common/app_settings_read.c','src/apps/common/app_settings_load.c','src/apps/common/app_settings_schema.c') @() $false
$map=Get-Content (Join-Path $work 'GAMECFG.map') -Raw
$size=([IO.File]::ReadAllBytes((Join-Path $work 'GAMECFG.bin'))).Length
$entry=Address $map '_app_overlay_api'
$bss=Address $map $(if($Machine -eq '6502'){'__BSS_RUN__'}else{'__BSS_head'})
$bssSize=if($Machine -eq '6502'){Address $map '__BSS_SIZE__'}else{(Address $map '__BSS_UNINITIALIZED_head')-$bss}
Build 'stub' @($startup,$syscall,'src/apps/utils/gamecfg.c','src/apps/common/app_settings_save.c','src/apps/common/app_overlay.c') @(
    '-DAPP_OVERLAY_NO_INPUT_CAPTURE',"-DCFG_CODE_BYTES=$size","-DCFG_CODE_ENTRY=$entry",
    "-DCFG_CODE_BSS=$bss","-DCFG_CODE_BSS_BYTES=$bssSize") $true 'GAMECFG'
Build-SharedFileWriter
