[CmdletBinding()]
param([ValidateSet('VI','EDIT')][string]$Frontend='VI',
      [Parameter(Mandatory=$true)][ValidateSet('6502','z80')][string]$Machine,
      [string]$OutDir='output',[string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{''}))
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
. (Join-Path $PSScriptRoot '../common/app_overlay_build.ps1')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$outputRoot=if([IO.Path]::IsPathRooted($OutDir)){$OutDir}else{Join-Path $repoRoot $OutDir}
$out=Join-Path $outputRoot $Machine
$work=Join-Path $out ($Frontend.ToLower()+'-build')
New-Item -ItemType Directory -Force -Path $work | Out-Null
$syscall=if($Machine -eq '6502'){'src/platform/6502/app/app_syscall.s'}else{'src/platform/z80/app/app_syscall.asm'}
$startup=if($Machine -eq '6502'){'src/platform/6502/app/transient_start.s'}else{'src/platform/z80/app/transient_start.asm'}
$io=if($Machine -eq 'z80'){@('src/platform/z80/common/io_z80.asm')}else{@()}
Build 'ELIB' (@($syscall,'src/apps/common/app_editor_input.c','src/apps/common/app_editor_library.c','src/apps/common/app_editor_command.c','src/apps/common/app_editor_buffers.c','src/apps/common/app_editor_load.c','src/apps/common/app_editor_model.c','src/apps/common/app_editor_search.c','src/apps/common/app_text_buffer.c','src/apps/common/app_overlay_cache.c')+$io) @('-DAPP_EDITOR_LIBRARY') $false
$libraryMap=Get-Content (Join-Path $work 'ELIB.map') -Raw
$libraryBytes=([IO.File]::ReadAllBytes((Join-Path $work 'ELIB.bin'))).Length
$libraryEntry=Address $libraryMap '_app_overlay_api'
$libraryBss=Address $libraryMap $(if($Machine -eq '6502'){'__BSS_RUN__'}else{'__BSS_head'})
$libraryBssBytes=if($Machine -eq '6502'){Address $libraryMap '__BSS_SIZE__'}else{(Address $libraryMap '__BSS_UNINITIALIZED_head')-$libraryBss}
$ui='src/apps/os/'+$Frontend.ToLower()
$uiDefines=@('-DAPP_EDITOR_DEFER');if($Frontend -eq 'EDIT'){$uiDefines+=@('-DAPP_EDITOR_MODELESS')}

Build $Frontend (@($syscall,'src/apps/common/app_editor_input.c',($ui+'/'+$Frontend.ToLower()+'_model.c'),($ui+'/'+$Frontend.ToLower()+'_screen.c'),'src/apps/common/app_editor_model.c','src/apps/common/app_editor_defer.c','src/apps/common/app_editor_screen.c','src/apps/common/app_text_buffer.c',
    'src/apps/common/app_terminal.c','src/apps/common/app_platform_terminal.c','src/apps/common/app_platform_vera.c',
    'src/apps/common/app_overlay_cache.c')+$io) $uiDefines $false
$map=Get-Content (Join-Path $work "$Frontend.map") -Raw
$bytes=([IO.File]::ReadAllBytes((Join-Path $work "$Frontend.bin"))).Length
$entry=Address $map '_app_overlay_api'
$bss=Address $map $(if($Machine -eq '6502'){'__BSS_RUN__'}else{'__BSS_head'})
$bssBytes=if($Machine -eq '6502'){Address $map '__BSS_SIZE__'}else{(Address $map '__BSS_UNINITIALIZED_head')-$bss}
$frontendDefines=@();if($Frontend -eq 'EDIT'){$frontendDefines+=@('-DAPP_EDITOR_MODELESS','-DAPP_OVERLAY_PICKER_SUPPORT','-DAPP_OVERLAY_DIALOG_SUPPORT')}
$stubSources=@($startup,$syscall,($ui+'/'+$Frontend.ToLower()+'_app.c'),'src/apps/common/app_overlay.c')
if($Frontend -eq 'EDIT'){$stubSources+='src/apps/common/app_file_picker.c'}
Build 'stub' $stubSources ($frontendDefines+@(
    "-DELIB_CODE_BYTES=$libraryBytes","-DELIB_CODE_ENTRY=$libraryEntry","-DELIB_CODE_BSS=$libraryBss","-DELIB_CODE_BSS_BYTES=$libraryBssBytes",'-DAPP_OVERLAY_NO_INPUT_CAPTURE','-DAPP_OVERLAY_NATIVE_HEADER','-DAPP_OVERLAY_VERSION=16',"-D${Frontend}_CODE_BYTES=$bytes","-D${Frontend}_CODE_ENTRY=$entry",
    "-D${Frontend}_CODE_BSS=$bss","-D${Frontend}_CODE_BSS_BYTES=$bssBytes")) $true $Frontend
Build-SharedFileWriter

& (Join-Path $PSScriptRoot 'build_file_picker.ps1') -Machine $Machine -OutDir $OutDir -ToolRoot $ToolRoot

if($Frontend -eq 'EDIT'){ Build 'EDIALOG' @('src/apps/os/edit/edit_dialog.c','src/apps/common/app_picker_model.c') @('-DAPP_PICKER_FLAT_WORK') $false; Build 'EPROMPT' @('src/apps/os/edit/edit_prompt.c') @() $false }
