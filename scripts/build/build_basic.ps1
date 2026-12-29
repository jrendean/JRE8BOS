[CmdletBinding()]
param([Parameter(Mandatory=$true)][ValidateSet('6502','z80')][string]$Machine,[string]$OutDir='output',[switch]$FrontendOnly,[switch]$InputDiagnostics,
      [string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{''}))
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$outputRoot=if([IO.Path]::IsPathRooted($OutDir)){$OutDir}else{Join-Path $repoRoot $OutDir}
$out=Join-Path $outputRoot $Machine
$work=Join-Path $out 'basic-build'
New-Item -ItemType Directory -Force -Path $work | Out-Null
. (Join-Path $PSScriptRoot '../common/app_overlay_build.ps1')
$syscall=if($Machine -eq '6502'){'src/platform/6502/app/app_syscall.s'}else{'src/platform/z80/app/app_syscall.asm'}
$startup=if($Machine -eq '6502'){'src/platform/6502/app/transient_start.s'}else{'src/platform/z80/app/transient_start.asm'}
$io=if($Machine -eq 'z80'){@('src/platform/z80/common/io_z80.asm')}else{@()}
if(!$FrontendOnly) {
    $mathSources=@('src/apps/common/app_random.c','src/apps/os/basic/basic_real.c','src/apps/os/basic/basic_value.c')
    if($Machine -eq '6502') { $mathSources+='src/platform/6502/app/basic_real.s' }
    Build 'BASICNUM' $mathSources @('-DBASIC_MATH_MODULE') $false
}
if(!$FrontendOnly) { Build 'BASIC' @('src/apps/os/basic/basic.c','src/apps/os/basic/basic_channels.c','src/apps/os/basic/basic_line_number.c','src/apps/os/basic/basic_prepare.c','src/apps/os/basic/basic_value.c','src/apps/os/basic/basic_guest.c','src/apps/os/basic/basic_store.c','src/apps/os/basic/basic_overlay.c','src/apps/common/app_overlay_cache.c') @('-DBASIC_ENGINE') $false }
$engineMap=Get-Content (Join-Path $work 'BASIC.map') -Raw
$engineEntry=Address $engineMap '_app_overlay_api'
$engineBytes=([IO.File]::ReadAllBytes((Join-Path $work 'BASIC.bin'))).Length
$engineBss=Address $engineMap $(if($Machine -eq '6502'){'__BSS_RUN__'}else{'__BSS_head'})
$engineBssBytes=if($Machine -eq '6502'){Address $engineMap '__BSS_SIZE__'}else{(Address $engineMap '__BSS_UNINITIALIZED_head')-$engineBss}
# Current engine DATA is cc65's three-byte jump vector, or empty on Z80.
# Fail closed if compiler/library changes invalidate this immutable-suffix rule.
if($Machine -eq '6502') {
    $engineData=Address $engineMap '__DATA_RUN__'
    $engineDataBytes=Address $engineMap '__DATA_SIZE__'
    if($engineData -ne 0x4200){throw 'Engine mutable DATA is not a prefix'}
} else {
    $engineDataBytes=0
    foreach($section in @('data_driver','data_font','data_clib','data_lib','data_compiler','data_user','data_pcm_low')) {
        if((Address $engineMap "__$($section)_size") -ne 0){throw 'Z80 engine has mutable initialized DATA; define its prefix before tail reuse'}
    }
}
if(!$FrontendOnly) { Build 'BASICCTL' (@($syscall,'src/apps/os/basic/basic_control.c','src/apps/os/basic/basic_report.c','src/apps/os/basic/basic_string_commit.c','src/apps/os/basic/basic_string_store.c','src/apps/os/basic/basic_store.c','src/apps/common/app_bitmap_text.c','src/apps/common/app_platform_vera.c','src/apps/common/app_overlay_cache.c')+$io) @('-DBASIC_CONTROL_MODULE') $false }
$controlMap=Get-Content (Join-Path $work 'BASICCTL.map') -Raw
$controlBytes=([IO.File]::ReadAllBytes((Join-Path $work 'BASICCTL.bin'))).Length
$controlBss=Address $controlMap $(if($Machine -eq '6502'){'__BSS_RUN__'}else{'__BSS_head'})
$controlBssBytes=if($Machine -eq '6502'){Address $controlMap '__BSS_SIZE__'}else{(Address $controlMap '__BSS_UNINITIALIZED_head')-$controlBss}
$controlEntry=Address $controlMap '_app_overlay_api'
if(!$FrontendOnly) {
    Build 'BASICDEV' (@($syscall,'src/apps/common/app_overlay_cache.c','src/apps/os/basic/basic_device.c','src/apps/os/basic/basic_arguments.c','src/apps/os/basic/basic_value.c','src/apps/os/basic/basic_store.c',
        'src/apps/common/app_input_state.c','src/apps/common/app_vera_gfx.c','src/apps/common/app_vera_transfer.c','src/apps/common/app_vera_sprite.c','src/apps/common/app_graphics_session.c',
        'src/apps/common/app_frame.c','src/apps/common/app_vera_audio.c','src/apps/common/app_psg_effect.c','src/apps/common/app_psg_presets.c','src/apps/common/app_bitmap.c','src/apps/common/app_platform_vera_fill.c','src/apps/common/app_platform_vera.c')+$io) @('-DBASIC_IO_MODULE','-DBASIC_DEVICE_MODULE','-DAPP_BITMAP_NO_CIRCLE') $false
}
$deviceMap=Get-Content (Join-Path $work 'BASICDEV.map') -Raw
$deviceBytes=([IO.File]::ReadAllBytes((Join-Path $work 'BASICDEV.bin'))).Length
$deviceBss=Address $deviceMap $(if($Machine -eq '6502'){'__BSS_RUN__'}else{'__BSS_head'})
$deviceBssBytes=if($Machine -eq '6502'){Address $deviceMap '__BSS_SIZE__'}else{(Address $deviceMap '__BSS_UNINITIALIZED_head')-$deviceBss}
$deviceEntry=Address $deviceMap '_app_overlay_api'
# BASIC-A: device $8400..$BFFF, aligned input $C000..$DFFF, control $E000..$FFFE.
if($controlBytes -gt 8191 -or $deviceBytes -gt 15360) { throw 'BASIC module exceeds its private cache slot' }
if(!$FrontendOnly) { Build 'BASICIO' (@('src/apps/os/basic/basic_io.c','src/apps/os/basic/basic_line_number.c','src/apps/os/basic/basic_string_target.c','src/apps/os/basic/basic_string_mail.c','src/apps/os/basic/basic_value.c','src/apps/os/basic/basic_store.c','src/apps/os/basic/basic_io_overlay.c','src/apps/common/app_overlay_cache.c','src/apps/common/app_platform_led.c','src/drivers/driver_led_bank.c')+$io) @('-DBASIC_IO_MODULE') $false }
if(!$FrontendOnly) { Build 'BASICSTR' @('src/apps/os/basic/basic_real_print.c','src/apps/os/basic/basic_prepare.c','src/apps/common/app_capabilities.c','src/apps/os/basic/basic_string.c','src/apps/os/basic/basic_string_store.c','src/apps/os/basic/basic_string_target.c','src/apps/os/basic/basic_string_mail.c','src/apps/os/basic/basic_string_execute.c','src/apps/os/basic/basic_value.c','src/apps/os/basic/basic_store.c','src/apps/os/basic/basic_io_overlay.c','src/apps/common/app_overlay_cache.c') @('-DBASIC_STRING_MODULE') $false }
if(!$FrontendOnly) { Build 'BASICEXT' @('src/apps/os/basic/basic_real_print.c','src/apps/common/app_capabilities.c','src/apps/os/basic/basic_prepare.c','src/apps/os/basic/basic_string.c','src/apps/os/basic/basic_string_store.c','src/apps/os/basic/basic_string_target.c','src/apps/os/basic/basic_string_mail.c','src/apps/os/basic/basic_value.c','src/apps/os/basic/basic_store.c','src/apps/os/basic/basic_io_overlay.c','src/apps/common/app_overlay_cache.c') @('-DBASIC_STRING_MODULE','-DBASIC_EXT_MODULE') $false }
if(!$FrontendOnly) { Build 'BASICMEM' (@('src/apps/os/basic/basic_memory.c','src/apps/os/basic/basic_files.c','src/apps/os/basic/basic_sprite.c','src/apps/os/basic/basic_arguments.c','src/apps/common/app_vera_transfer.c','src/apps/common/app_vera_sprite.c','src/apps/common/app_bitmap_text.c','src/apps/common/app_platform_vera.c','src/apps/os/basic/basic_string_store.c','src/apps/os/basic/basic_string_target.c','src/apps/os/basic/basic_value.c','src/apps/os/basic/basic_store.c','src/apps/os/basic/basic_io_overlay.c','src/apps/common/app_overlay_cache.c')+$io) @('-DBASIC_MEMORY_MODULE') $false }
if(!$FrontendOnly) { Build 'BASICFIL' (@('src/apps/os/basic/basic_file.c','src/apps/common/app_platform_lcd.c','src/drivers/driver_hd44780.c','src/apps/os/basic/basic_channels.c','src/apps/os/basic/basic_arguments.c','src/apps/common/app_bitmap_scroll.c','src/apps/common/app_bitmap.c','src/apps/common/app_sprite_visibility.c','src/apps/common/app_sprite_load.c','src/apps/common/app_vera_gfx.c','src/apps/common/app_vera_transfer.c','src/apps/common/app_vera_sprite.c','src/apps/common/app_platform_vera_fill.c','src/apps/common/app_platform_vera.c','src/apps/common/app_text_read.c','src/apps/os/basic/basic_string_target.c','src/apps/os/basic/basic_string_mail.c','src/apps/os/basic/basic_value.c','src/apps/os/basic/basic_store.c','src/apps/common/app_overlay_cache.c')+$io) @('-DBASIC_FILE_MODULE','-DAPP_LCD_CHECKED','-DBASIC_IO_MODULE','-DAPP_VERA_TRANSFER_ONLY','-DAPP_VERA_READ','-DAPP_BITMAP_CIRCLE_ONLY') $false }
if(!$FrontendOnly) { Build 'BASICRTC' (@('src/apps/os/basic/basic_clock.c','src/apps/common/app_overlay_cache.c','src/apps/os/basic/basic_source.c','src/apps/os/basic/basic_store.c','src/apps/common/app_platform_i2c.c','src/drivers/i2c.c','src/drivers/rtc_mcp7940n.c')+$io) @('-DRTC_READ_ONLY') $false }
$cacheDefines=@()
foreach($pair in @(@('BASICIO','IO'),@('BASICSTR','STR'),@('BASICMEM','MEM'),@('BASICFIL','FIL'),@('BASICEXT','EXT'),@('BASICRTC','RTC'))) {
    $map=Get-Content (Join-Path $work ($pair[0]+'.map')) -Raw
    $bytes=([IO.File]::ReadAllBytes((Join-Path $work ($pair[0]+'.bin')))).Length
    if($pair[0] -eq 'BASICRTC' -and $bytes -gt 15360) { throw 'BASICRTC exceeds shared device cache slot' }
    if($bytes -gt 16384 -or $engineBytes -gt 16384) { throw 'BASIC spare-source cache slot exceeded' }
    $bss=Address $map $(if($Machine -eq '6502'){'__BSS_RUN__'}else{'__BSS_head'})
    $bssBytes=if($Machine -eq '6502'){Address $map '__BSS_SIZE__'}else{(Address $map '__BSS_UNINITIALIZED_head')-$bss}
    $prefix=$pair[1]; $sizeName=if($prefix -eq 'IO'){'IO_BYTES_IMAGE'}else{$prefix+'_BYTES'}
    $cacheDefines+="-DBASIC_$sizeName=$bytes","-DBASIC_$($prefix)_ENTRY=$(Address $map '_app_overlay_api')","-DBASIC_$($prefix)_BSS=$bss","-DBASIC_$($prefix)_BSS_BYTES=$bssBytes"
}
if($InputDiagnostics -and $Machine -ne 'z80') { throw 'Input diagnostics currently require Z80' }
$diagDefines=if($InputDiagnostics){@('-DBASIC_INPUT_DIAGNOSTICS')}else{@()}
$frontendInput=if($Machine -eq 'z80'){@('src/apps/os/basic/basic_mouse_queue.c')}else{@()}
Build 'stub' (@($startup,$syscall,'src/apps/os/basic/basic_app.c','src/apps/common/app_overlay.c')+$io+$frontendInput) (@("-DAPP_OVERLAY_VERSION=29","-DAPP_OVERLAY_BASIC_MATH","-DBASIC_ENGINE_DATA_BYTES=$engineDataBytes","-DBASIC_ENGINE_BYTES=$engineBytes","-DBASIC_ENGINE_ENTRY=$engineEntry","-DBASIC_ENGINE_BSS=$engineBss","-DBASIC_ENGINE_BSS_BYTES=$engineBssBytes","-DBASIC_CONTROL_BYTES=$controlBytes","-DBASIC_CONTROL_BSS=$controlBss","-DBASIC_CONTROL_BSS_BYTES=$controlBssBytes","-DBASIC_CONTROL_ENTRY=$controlEntry","-DBASIC_DEVICE_BYTES=$deviceBytes","-DBASIC_DEVICE_BSS=$deviceBss","-DBASIC_DEVICE_BSS_BYTES=$deviceBssBytes","-DBASIC_DEVICE_ENTRY=$deviceEntry")+$cacheDefines+$diagDefines) $true
if($FrontendOnly) { return }
Build-SharedFileWriter
