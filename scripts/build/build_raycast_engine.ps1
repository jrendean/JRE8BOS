param([Parameter(Mandatory=$true)][ValidateSet('6502','z80')][string]$Machine,[string]$OutDir='output',[string]$ToolRoot='',[switch]$CProjection,[switch]$PageColumn,[switch]$NativeSine,[switch]$ByteCells)
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
. (Join-Path $PSScriptRoot '../common/app_overlay_build.ps1')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$out=Join-Path $(if([IO.Path]::IsPathRooted($OutDir)){$OutDir}else{Join-Path $repoRoot $OutDir}) $Machine
$work=Join-Path $out 'raycast-build'
New-Item -ItemType Directory -Force $work | Out-Null
Push-Location $repoRoot
try {
    $sources=@('src/apps/games/raycast/engine.c','src/apps/games/raycast/model.c','src/apps/games/raycast/game.c')
    $defines=@('-DRC_ENGINE_MODULE')
    if($ByteCells) {$defines+='-DRC_CELL_BYTES'}
    if($NativeSine) {
        if($CProjection) {throw 'Native sine is grouped with the native projection backend'}
        $defines+='-DRC_SINE_NATIVE'
        $defines+=if($Machine -eq '6502'){@('--asm-define','RC_SINE_NATIVE')}else{'-Ca-DRC_SINE_NATIVE'}
    }
    if($PageColumn) {
        $defines+='-DRC_PAGE_COLUMN'
        if($Machine -eq 'z80') {$sources+='src/platform/z80/app/raycast_column_buffer_z80.asm'}
        else {
            if($CProjection) {throw '6502 page column is grouped with the native geometry backend'}
            $defines+=@('--asm-define','RC_PAGE_COLUMN_6502')
        }
    }
    if(!$CProjection) {
        $defines+='-DRC_PROJECT_NATIVE'
        $sources+=if($Machine -eq '6502'){'src/platform/6502/app/raycast_project_6502.s'}else{'src/platform/z80/app/raycast_project_z80.asm'}
    }
    Build 'RAYENG' $sources $defines $false
    if($PageColumn -and $Machine -eq 'z80') {
        $text=Get-Content (Join-Path $work 'RAYENG.map') -Raw
        $buffer=Address $text '_rc_column_buffer'
        if(($buffer -band 255) -or $buffer -lt (Address $text '__BSS_head') -or $buffer+144 -gt (Address $text '__BSS_UNINITIALIZED_head')){throw 'RAYENG column alignment/ownership failed'}
    }
    if($PageColumn -and $Machine -eq '6502') {
        $text=Get-Content (Join-Path $work 'RAYENG.map') -Raw
        $buffer=Address $text '_rc_column_buffer'
        if(($buffer -band 255) -or $buffer -ne (Address $text '__RC_COLUMN_RUN__') -or $buffer+144 -gt (Address $text '__BSS_RUN__')) {throw '6502 column alignment/ownership failed'}
        $header=[IO.File]::ReadAllBytes((Join-Path $out 'RAYENG.OVL'))
        if([BitConverter]::ToUInt16($header,14) -ne $buffer -or $buffer+144 -gt $buffer+[BitConverter]::ToUInt16($header,16)) {throw '6502 column missing from declared module BSS'}
    }
    Build 'RAYMENU' @('src/apps/games/raycast/menu.c') @() $false
}
finally {Pop-Location}
