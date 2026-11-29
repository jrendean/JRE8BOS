[CmdletBinding()]
param([Parameter(Mandatory=$true)][ValidateSet('6502','z80')][string]$Machine,
      [string]$OutDir='output',[string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{''}))
. (Join-Path $PSScriptRoot 'toolchain.ps1')
. (Join-Path $PSScriptRoot 'app_overlay_build.ps1')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot -Parent
$outputRoot=if([IO.Path]::IsPathRooted($OutDir)){$OutDir}else{Join-Path $repoRoot $OutDir}
$out=Join-Path $outputRoot $Machine
$work=Join-Path $out 'vi-build'
New-Item -ItemType Directory -Force -Path $work | Out-Null
$syscall=if($Machine -eq '6502'){'src/platform/6502/app/app_syscall.s'}else{'src/platform/z80/app/app_syscall.asm'}
$startup=if($Machine -eq '6502'){'src/platform/6502/app/transient_start.s'}else{'src/platform/z80/app/transient_start.asm'}
$io=if($Machine -eq 'z80'){@('src/platform/z80/common/io_z80.asm')}else{@()}
Build 'VI' (@($syscall,'src/apps/vi/vi_model.c','src/apps/vi/vi_screen.c','src/apps/app_text_buffer.c',
    'src/apps/app_terminal.c','src/apps/app_platform_terminal.c','src/apps/app_platform_vera.c',
    'src/apps/app_control.c','src/apps/app_overlay_cache.c')+$io) @() $false
$map=Get-Content (Join-Path $work 'VI.map') -Raw
$bytes=([IO.File]::ReadAllBytes((Join-Path $work 'VI.bin'))).Length
$entry=Address $map '_app_overlay_api'
$bss=Address $map $(if($Machine -eq '6502'){'__BSS_RUN__'}else{'__BSS_head'})
$bssBytes=if($Machine -eq '6502'){Address $map '__BSS_SIZE__'}else{(Address $map '__BSS_UNINITIALIZED_head')-$bss}
Build 'stub' @($startup,$syscall,'src/apps/vi/vi_app.c','src/apps/app_overlay.c') @(
    '-DAPP_OVERLAY_NO_INPUT_CAPTURE',"-DVI_CODE_BYTES=$bytes","-DVI_CODE_ENTRY=$entry",
    "-DVI_CODE_BSS=$bss","-DVI_CODE_BSS_BYTES=$bssBytes") $true 'VI'
$rtc=if($Machine -eq '6502'){'src/platform/6502/app/rtc_timestamp_6502.s'}else{'src/platform/z80/app/rtc_timestamp_z80.asm'}
$read=if($Machine -eq '6502'){'src/platform/6502/common/vera_sd_read_6502.s'}else{'src/platform/z80/common/vera_sd_read_z80.asm'}
$write=if($Machine -eq '6502'){'src/platform/6502/common/vera_sd_write_6502.s'}else{'src/platform/z80/common/vera_sd_write_z80.asm'}
Build 'FWRITE' (@('src/apps/app_file_overlay.c','src/apps/app_fat_file_write.c','src/apps/app_platform_block.c',
    'src/drivers/driver_vera_sd.c','src/drivers/driver_vera_sd_write.c','src/drivers/block_device.c','src/drivers/block_device_write.c',
    'src/drivers/fat_read.c','src/drivers/fat_write_common.c','src/drivers/fat_timestamp.c','src/drivers/fat_file_write.c',
    $rtc,$read,$write)+$io) @('-DFAT_MUTATION_ONLY','-DFAT_FILE_STREAM') $false
