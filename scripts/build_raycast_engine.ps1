param([Parameter(Mandatory=$true)][ValidateSet('6502','z80')][string]$Machine,[string]$OutDir='output',[string]$ToolRoot='',[switch]$CProjection,[switch]$PageColumn)
. (Join-Path $PSScriptRoot 'toolchain.ps1')
. (Join-Path $PSScriptRoot 'app_overlay_build.ps1')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot -Parent
$out=Join-Path $(if([IO.Path]::IsPathRooted($OutDir)){$OutDir}else{Join-Path $repoRoot $OutDir}) $Machine
$work=Join-Path $out 'raycast-build'
New-Item -ItemType Directory -Force $work | Out-Null
Push-Location $repoRoot
try {
    $sources=@('src/apps/games/raycast/engine.c','src/apps/games/raycast/model.c','src/apps/games/raycast/game.c')
    $defines=@('-DRC_ENGINE_MODULE')
    if($PageColumn -and $Machine -eq 'z80') {
        $defines+='-DRC_PAGE_COLUMN'
        $sources+='src/platform/z80/app/raycast_column_buffer_z80.asm'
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
    Build 'RAYMENU' @('src/apps/games/raycast/menu.c') @() $false
}
finally {Pop-Location}
