param([switch]$Guest,[switch]$GuestOnly,[switch]$Faults,[ValidateSet('6502','z80')][string[]]$Machine=@('6502','z80'))
$ErrorActionPreference='Stop'
$repo=Split-Path $PSScriptRoot -Parent
. (Join-Path $PSScriptRoot 'toolchain.ps1')
Push-Location $repo
try {
    if(!$GuestOnly) {
    $modelSources=@('tests/games/raycast/model_test.c','tests/games/raycast/ray_reference.c','src/apps/games/raycast/model.c','src/apps/games/raycast/geometry.c','src/apps/games/raycast/game.c')
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-order -Definitions RC_ORDER_NATIVE_6502 -Sources @('tests/games/raycast/order_test.c','src/apps/games/raycast/render_order.c') -Sources6502 @('src/platform/6502/app/raycast_order_6502.s') -SymbolPrefix order_test -Z80Define ORDER_Z80_TEST
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-project -Definitions RC_PROJECT_NATIVE -Sources @('tests/games/raycast/project_test.c','src/apps/games/raycast/model.c') -Sources6502 @('src/platform/6502/app/raycast_project_6502.s') -SourcesZ80 @('src/platform/z80/app/raycast_project_z80.asm') -SymbolPrefix project_test -Z80Define PROJECT_Z80_TEST -MaxCycles 2000000000
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-fused -Definitions @('RC_FUSED_CAST','RC_PROJECT_NATIVE','RC_RAY_CACHE','RC_NATIVE_RAY','RC_NATIVE_RAY_Z80') -Sources $modelSources -Sources6502 @('src/platform/6502/app/raycast_arithmetic_6502.s','src/platform/6502/app/raycast_cast_6502.s','src/platform/6502/app/raycast_ray_6502.s','src/platform/6502/app/raycast_project_6502.s') -SourcesZ80 @('src/apps/games/raycast/arithmetic.c','src/apps/games/raycast/ray_cached_z80.c','src/platform/z80/app/raycast_ray_z80.asm','src/platform/z80/app/raycast_cast_z80.asm','src/platform/z80/app/raycast_project_z80.asm') -SymbolPrefix rc_test -Z80Define RC_Z80_TEST -MaxCycles 2000000000
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-foreground -Sources @('tests/games/raycast/foreground_test.c','tests/games/raycast/foreground_reference.c') -Sources6502 @('src/platform/6502/app/raycast_foreground_6502.s') -SourcesZ80 @('src/platform/z80/app/raycast_foreground_z80.asm') -SymbolPrefix fg_test -Z80Define FG_Z80_TEST -MaxCycles 2000000000
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-map -Sources @('tests/games/raycast/map_test.c','src/apps/games/raycast/model.c') -SymbolPrefix map_test -Z80Define MAP_Z80_TEST
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-model -Sources ($modelSources+@('src/apps/games/raycast/dda.c','src/apps/games/raycast/arithmetic.c')) -SymbolPrefix rc_test -Z80Define RC_Z80_TEST -MaxCycles 2000000000
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-model-native -Definitions RC_NATIVE_DDA -Sources $modelSources -Sources6502 @('src/platform/6502/app/raycast_dda_6502.s','src/platform/6502/app/raycast_arithmetic_6502.s') -SourcesZ80 @('src/platform/z80/app/raycast_dda_z80.asm','src/apps/games/raycast/arithmetic.c') -SymbolPrefix rc_test -Z80Define RC_Z80_TEST -MaxCycles 2000000000
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-wall -Sources @('tests/games/raycast/wall_test.c','tests/games/raycast/wall_reference.c') -Sources6502 @('src/platform/6502/app/raycast_wall_6502.s') -SourcesZ80 @('src/platform/z80/app/raycast_wall_z80.asm') -SymbolPrefix wall_test -Z80Define WALL_Z80_TEST -MaxCycles 1500000000
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-dda -Sources @('tests/games/raycast/dda_test.c','tests/games/raycast/dda_reference.c') -Sources6502 @('src/platform/6502/app/raycast_dda_6502.s') -SourcesZ80 @('src/platform/z80/app/raycast_dda_z80.asm') -SymbolPrefix dda_test -Z80Define DDA_Z80_TEST
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-arithmetic -Sources @('tests/games/raycast/arithmetic_test.c') -Sources6502 @('src/platform/6502/app/raycast_arithmetic_6502.s') -SourcesZ80 @('src/apps/games/raycast/arithmetic.c') -SymbolPrefix arith_test -Z80Define ARITH_Z80_TEST
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-span -Sources @('tests/games/raycast/span_test.c','src/apps/app_platform_vera_write_span.c') -SymbolPrefix span_test -Z80Define SPAN_Z80_TEST
    & (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name raycast-even-rect -Sources @('tests/games/raycast/even_rect_test.c','src/apps/app_bitmap_rect.c') -Definitions APP_BITMAP_EVEN_RECT -SymbolPrefix even_rect_test -Z80Define EVEN_RECT_Z80_TEST
    $root=Join-Path $repo 'output/tests/raycast'
    New-Item -ItemType Directory -Force $root | Out-Null
    $asm=Join-Path $root 'span-mmio.s'
    & (Resolve-ToolchainTool -Tool cc65 -Command cc65) --cpu 65C02 --static-locals -Os -D_6502 -DJRE8BOS_APP -Isrc/apps -o $asm src/apps/app_platform_vera_write_span.c
    if($LASTEXITCODE){throw 'RAYCAST MMIO compilation failed'}
    $code=Get-Content -LiteralPath $asm -Raw
    if($code -notmatch '(?im)^\s*sta\s+\$FE63\s*$' -or $code -match '(?im)^\s*sta\s+\$FE6[03],') {throw 'DATA0 buffer write must remain unindexed'}
    Write-Output 'PASS: unindexed 6502 DATA0 buffer stores'
    }
    if($Guest -or $GuestOnly) {
        if(!$GuestOnly) {
        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1') -Kernel columns
        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1') -Kernel columns -Reference
        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1') -Kernel half-columns
        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1') -Kernel half-columns -Reference
        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1')
        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1') -Reference
        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1') -Kernel sweep
        & (Join-Path $PSScriptRoot 'test_raycast_native.ps1') -Kernel sweep -Reference
        }
        $root=Join-Path $repo 'output/tests/raycast'
        New-Item -ItemType Directory -Force $root | Out-Null
        $exe=Build-HostGuestHarness -Source 'tests/games/raycast/guest.c' -Destination "$root/guest.exe"
        foreach($cpu in $Machine) {
            foreach($module in @('RAYENG','RAYMENU')) {
                $bytes=[IO.File]::ReadAllBytes((Join-Path $repo "output/$cpu/$module.OVL"))
                $base=[BitConverter]::ToUInt16($bytes,8);$size=[BitConverter]::ToUInt16($bytes,10)
                $bss=[BitConverter]::ToUInt16($bytes,14);$bssSize=[BitConverter]::ToUInt16($bytes,16)
                if($base -ne 0x1000 -or $base+$size -gt 0x2600 -or $bss+$bssSize -gt 0x2600 -or $bytes.Length -ne $size+20) {throw "Invalid $cpu $module module bounds"}
            }
            $map=Get-Content "output/$cpu/RAYCAST.map" -Raw
            if($cpu -eq '6502') {
                $match=[regex]::Match($map,'__RAM_LAST__\s+([0-9A-F]+)')
                if(!$match.Success -or [Convert]::ToInt32($match.Groups[1].Value,16) -gt 0x7D00) {throw 'RAYCAST 6502 exceeds the 512-byte stack gate'}
            } else {
                $match=[regex]::Match($map,'__BSS_UNINITIALIZED_head\s*= \$([0-9A-F]+)')
                if(!$match.Success -or [Convert]::ToInt32($match.Groups[1].Value,16) -gt 0x7E00 -or (Get-Item "output/$cpu/RAYCAST.COM").Length -gt (0x7800-0x2D00)) {throw 'RAYCAST Z80 overlaps fixed BSS or boot vectors'}
            }
            $rom="output/rom/$cpu/rom_burn.bin"
            $preference=$ErrorActionPreference
            try {
                $ErrorActionPreference='Continue'
                & $exe $cpu $rom "output/emulator/images/$cpu/sdcard.img" "output/$cpu/RAYCAST.map" "$root/frame" 2>&1 | ForEach-Object {Write-Output "$_"}
                $code=$LASTEXITCODE
            } finally {$ErrorActionPreference=$preference}
            if($code) {throw "RAYCAST $cpu guest failed"}
            if($Faults) {
                foreach($target in @('menu','engine')) {
                    $caseRoot=Join-Path $root ("fault-$cpu-$target-"+[guid]::NewGuid().ToString('N'))
                    $staged=Join-Path $caseRoot 'sd';New-Item -ItemType Directory -Force $staged | Out-Null
                    Copy-Item -Path "output/sd/$cpu/*" -Destination $staged -Recurse
                    if($target -eq 'menu') {Remove-Item -LiteralPath (Join-Path $staged 'GAMES/RAYMENU.OVL')}
                    else {$path=Join-Path $staged 'GAMES/RAYENG.OVL';$bytes=[IO.File]::ReadAllBytes($path);$bytes[$bytes.Length-1]=$bytes[$bytes.Length-1] -bxor 1;[IO.File]::WriteAllBytes($path,$bytes)}
                    $image=Join-Path $caseRoot 'sd.img'
                    & (Join-Path $PSScriptRoot 'create_sd_image.ps1') -Source $staged -Destination $image | Out-Null
                    $env:JRE8BOS_RAYCAST_FAULT=$target
                    try {& $exe $cpu $rom $image "output/$cpu/RAYCAST.map" "$root/fault";if($LASTEXITCODE){throw "RAYCAST $cpu $target fault failed"}}
                    finally {Remove-Item Env:JRE8BOS_RAYCAST_FAULT}
                }
            }
        }
    }
} finally {Pop-Location}
