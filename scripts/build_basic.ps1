[CmdletBinding()]
param([Parameter(Mandatory=$true)][ValidateSet('6502','z80')][string]$Machine,[string]$OutDir='output',[switch]$FrontendOnly,[switch]$InputDiagnostics,
      [string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{''}))
. (Join-Path $PSScriptRoot 'toolchain.ps1')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot -Parent
$outputRoot=if([IO.Path]::IsPathRooted($OutDir)){$OutDir}else{Join-Path $repoRoot $OutDir}
$out=Join-Path $outputRoot $Machine
$work=Join-Path $out 'basic-build'
New-Item -ItemType Directory -Force -Path $work | Out-Null
. (Join-Path $PSScriptRoot 'app_overlay_build.ps1')
$syscall=if($Machine -eq '6502'){'src/platform/6502/app/app_syscall.s'}else{'src/platform/z80/app/app_syscall.asm'}
$startup=if($Machine -eq '6502'){'src/platform/6502/app/transient_start.s'}else{'src/platform/z80/app/transient_start.asm'}
$io=if($Machine -eq 'z80'){@('src/platform/z80/common/io_z80.asm')}else{@()}
if(!$FrontendOnly) { Build 'BASIC' @('src/apps/basic/basic.c','src/apps/basic/basic_channels.c','src/apps/basic/basic_line_number.c','src/apps/basic/basic_prepare.c','src/apps/basic/basic_value.c','src/apps/basic/basic_guest.c','src/apps/basic/basic_store.c','src/apps/basic/basic_overlay.c','src/apps/app_overlay_cache.c') @('-DBASIC_ENGINE') $false }
$engineMap=Get-Content (Join-Path $work 'BASIC.map') -Raw
$engineEntry=Address $engineMap '_app_overlay_api'
$engineBytes=([IO.File]::ReadAllBytes((Join-Path $work 'BASIC.bin'))).Length
$engineBss=Address $engineMap $(if($Machine -eq '6502'){'__BSS_RUN__'}else{'__BSS_head'})
$engineBssBytes=if($Machine -eq '6502'){Address $engineMap '__BSS_SIZE__'}else{(Address $engineMap '__BSS_UNINITIALIZED_head')-$engineBss}
if(!$FrontendOnly) { Build 'BASICCTL' (@($syscall,'src/apps/basic/basic_control.c','src/apps/basic/basic_report.c','src/apps/basic/basic_string_commit.c','src/apps/basic/basic_string_store.c','src/apps/basic/basic_store.c','src/apps/app_bitmap_text.c','src/apps/app_platform_vera.c','src/apps/app_overlay_cache.c')+$io) @('-DBASIC_CONTROL_MODULE') $false }
$controlMap=Get-Content (Join-Path $work 'BASICCTL.map') -Raw
$controlBytes=([IO.File]::ReadAllBytes((Join-Path $work 'BASICCTL.bin'))).Length
$controlBss=Address $controlMap $(if($Machine -eq '6502'){'__BSS_RUN__'}else{'__BSS_head'})
$controlBssBytes=if($Machine -eq '6502'){Address $controlMap '__BSS_SIZE__'}else{(Address $controlMap '__BSS_UNINITIALIZED_head')-$controlBss}
$controlEntry=Address $controlMap '_app_overlay_api'
if(!$FrontendOnly) {
    Build 'BASICDEV' (@($syscall,'src/apps/app_overlay_cache.c','src/apps/basic/basic_device.c','src/apps/basic/basic_arguments.c','src/apps/basic/basic_value.c','src/apps/basic/basic_store.c',
        'src/apps/app_input_state.c','src/apps/app_vera_gfx.c','src/apps/app_vera_transfer.c','src/apps/app_vera_sprite.c','src/apps/app_graphics_session.c',
        'src/apps/app_frame.c','src/apps/app_vera_audio.c','src/apps/app_psg_effect.c','src/apps/app_psg_presets.c','src/apps/app_bitmap.c','src/apps/app_platform_vera_fill.c','src/apps/app_platform_vera.c')+$io) @('-DBASIC_IO_MODULE','-DBASIC_DEVICE_MODULE','-DAPP_BITMAP_NO_CIRCLE') $false
}
$deviceMap=Get-Content (Join-Path $work 'BASICDEV.map') -Raw
$deviceBytes=([IO.File]::ReadAllBytes((Join-Path $work 'BASICDEV.bin'))).Length
$deviceBss=Address $deviceMap $(if($Machine -eq '6502'){'__BSS_RUN__'}else{'__BSS_head'})
$deviceBssBytes=if($Machine -eq '6502'){Address $deviceMap '__BSS_SIZE__'}else{(Address $deviceMap '__BSS_UNINITIALIZED_head')-$deviceBss}
$deviceEntry=Address $deviceMap '_app_overlay_api'
# Existing BASIC-A gap: CONTROL_OFFSET 33792 through INPUT_OFFSET 40960.
if($controlBytes -gt 7168 -or $deviceBytes -gt 16383) { throw 'BASIC module exceeds its private cache slot' }
if(!$FrontendOnly) { Build 'BASICIO' (@('src/apps/basic/basic_io.c','src/apps/basic/basic_line_number.c','src/apps/basic/basic_string_target.c','src/apps/basic/basic_string_mail.c','src/apps/basic/basic_value.c','src/apps/basic/basic_store.c','src/apps/basic/basic_io_overlay.c','src/apps/app_overlay_cache.c','src/apps/app_platform_led.c','src/drivers/driver_led_bank.c')+$io) @('-DBASIC_IO_MODULE') $false }
if(!$FrontendOnly) { Build 'BASICSTR' @('src/apps/app_random.c','src/apps/app_capabilities.c','src/apps/basic/basic_prepare.c','src/apps/basic/basic_string.c','src/apps/basic/basic_string_store.c','src/apps/basic/basic_string_target.c','src/apps/basic/basic_string_mail.c','src/apps/basic/basic_string_execute.c','src/apps/basic/basic_value.c','src/apps/basic/basic_store.c','src/apps/basic/basic_io_overlay.c','src/apps/app_overlay_cache.c') @('-DBASIC_STRING_MODULE') $false }
if(!$FrontendOnly) { Build 'BASICMEM' (@('src/apps/basic/basic_memory.c','src/apps/basic/basic_files.c','src/apps/basic/basic_sprite.c','src/apps/basic/basic_arguments.c','src/apps/app_vera_transfer.c','src/apps/app_vera_sprite.c','src/apps/app_bitmap_text.c','src/apps/app_platform_vera.c','src/apps/basic/basic_string_store.c','src/apps/basic/basic_string_target.c','src/apps/basic/basic_value.c','src/apps/basic/basic_store.c','src/apps/basic/basic_io_overlay.c','src/apps/app_overlay_cache.c')+$io) @('-DBASIC_MEMORY_MODULE') $false }
if(!$FrontendOnly) { Build 'BASICFIL' (@('src/apps/basic/basic_file.c','src/apps/basic/basic_channels.c','src/apps/basic/basic_arguments.c','src/apps/app_bitmap_scroll.c','src/apps/app_bitmap.c','src/apps/app_sprite_visibility.c','src/apps/app_sprite_load.c','src/apps/app_vera_gfx.c','src/apps/app_vera_transfer.c','src/apps/app_vera_sprite.c','src/apps/app_platform_vera_fill.c','src/apps/app_platform_vera.c','src/apps/app_text_read.c','src/apps/basic/basic_string_target.c','src/apps/basic/basic_string_mail.c','src/apps/basic/basic_value.c','src/apps/basic/basic_store.c','src/apps/app_overlay_cache.c')+$io) @('-DBASIC_FILE_MODULE','-DBASIC_IO_MODULE','-DAPP_VERA_TRANSFER_ONLY','-DAPP_VERA_READ','-DAPP_BITMAP_CIRCLE_ONLY') $false }
$cacheDefines=@()
foreach($pair in @(@('BASICIO','IO'),@('BASICSTR','STR'),@('BASICMEM','MEM'),@('BASICFIL','FIL'))) {
    $map=Get-Content (Join-Path $work ($pair[0]+'.map')) -Raw
    $bytes=([IO.File]::ReadAllBytes((Join-Path $work ($pair[0]+'.bin')))).Length
    if($bytes -gt 16384 -or $engineBytes -gt 16384) { throw 'BASIC spare-source cache slot exceeded' }
    $bss=Address $map $(if($Machine -eq '6502'){'__BSS_RUN__'}else{'__BSS_head'})
    $bssBytes=if($Machine -eq '6502'){Address $map '__BSS_SIZE__'}else{(Address $map '__BSS_UNINITIALIZED_head')-$bss}
    $prefix=$pair[1]; $sizeName=if($prefix -eq 'IO'){'IO_BYTES_IMAGE'}else{$prefix+'_BYTES'}
    $cacheDefines+="-DBASIC_$sizeName=$bytes","-DBASIC_$($prefix)_ENTRY=$(Address $map '_app_overlay_api')","-DBASIC_$($prefix)_BSS=$bss","-DBASIC_$($prefix)_BSS_BYTES=$bssBytes"
}
if($InputDiagnostics -and $Machine -ne 'z80') { throw 'Input diagnostics currently require Z80' }
$diagDefines=if($InputDiagnostics){@('-DBASIC_INPUT_DIAGNOSTICS')}else{@()}
$frontendInput=if($Machine -eq 'z80'){@('src/apps/basic/basic_mouse_queue.c')}else{@()}
Build 'stub' (@($startup,$syscall,'src/apps/basic/basic_app.c','src/apps/app_overlay.c')+$io+$frontendInput) (@("-DAPP_OVERLAY_VERSION=16","-DBASIC_ENGINE_BYTES=$engineBytes","-DBASIC_ENGINE_ENTRY=$engineEntry","-DBASIC_ENGINE_BSS=$engineBss","-DBASIC_ENGINE_BSS_BYTES=$engineBssBytes","-DBASIC_CONTROL_BYTES=$controlBytes","-DBASIC_CONTROL_BSS=$controlBss","-DBASIC_CONTROL_BSS_BYTES=$controlBssBytes","-DBASIC_CONTROL_ENTRY=$controlEntry","-DBASIC_DEVICE_BYTES=$deviceBytes","-DBASIC_DEVICE_BSS=$deviceBss","-DBASIC_DEVICE_BSS_BYTES=$deviceBssBytes","-DBASIC_DEVICE_ENTRY=$deviceEntry")+$cacheDefines+$diagDefines) $true
if($FrontendOnly) { return }
$rtc=if($Machine -eq '6502'){'src/platform/6502/app/rtc_timestamp_6502.s'}else{'src/platform/z80/app/rtc_timestamp_z80.asm'}
$read=if($Machine -eq '6502'){'src/platform/6502/common/vera_sd_read_6502.s'}else{'src/platform/z80/common/vera_sd_read_z80.asm'}
$write=if($Machine -eq '6502'){'src/platform/6502/common/vera_sd_write_6502.s'}else{'src/platform/z80/common/vera_sd_write_z80.asm'}
Build 'FWRITE' (@('src/apps/app_file_overlay.c','src/apps/app_fat_file_write.c','src/apps/app_platform_block.c',
    'src/drivers/driver_vera_sd.c','src/drivers/driver_vera_sd_write.c','src/drivers/block_device.c','src/drivers/block_device_write.c',
    'src/drivers/fat_read.c','src/drivers/fat_write_common.c','src/drivers/fat_timestamp.c','src/drivers/fat_file_write.c',$rtc,$read,$write)+$io) @('-DFAT_MUTATION_ONLY','-DFAT_FILE_STREAM') $false
