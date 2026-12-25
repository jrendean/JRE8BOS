param([switch]$IncludePhysical)
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
Push-Location $repo
try {
    foreach($name in @('RAYCAST.COM','RAYBENCH.COM','RAYENG.OVL','RAYMENU.OVL')) {
        if((Get-FileHash "output/z80/$name").Hash -ne (Get-FileHash "output/tests/raycast-z80-address/queue-ready/z80/$name").Hash){throw "Current selection differs from measured queue-ready case: $name"}
    }
    $timing=@();$costs=@();$scenes=@();$artifacts=@()
    foreach($case in @('baseline','packet','queue-ready')) {
        $log="output/logs/raycast-z80-address-$case.log";$id=-1;$scopesDone=$false
        foreach($line in Get-Content $log) {
            if($line -match '^BOARD cpu=z80 id=(\d+) mode=(\S+) phase=(\S+) cycles=(\d+) frames=(\d+) steps=(\d+) video=(\d+) health=(\d+)') {
                $scopesDone=$true
                $timing+=[pscustomobject]@{build=$case;trial=$Matches[1];mode=$Matches[2];phase=$Matches[3];cycles=[long]$Matches[4];frames=[int]$Matches[5];steps=$Matches[6];video=$Matches[7];health=$Matches[8];ms_10MHz=[long]$Matches[4]/10000;ms_per_frame_10MHz=[Math]::Round(([long]$Matches[4]/10000/[int]$Matches[5]),3);log=$log}
            }
            if(!$scopesDone) {
                if($line -match '^BENCH_COST cpu=z80 id=(\d+)'){$id=[int]$Matches[1]}
                if($line -match '^COST cpu=z80 kind=(\S+) cycles=(\d+)') {
                    if($id -lt 0 -or $id -gt 7){throw 'Unexpected cost trial'}
                    $costs+=[pscustomobject]@{build=$case;trial=$id;kind=$Matches[1];cycles=[long]$Matches[2];log=$log}
                }
            }
        }
        $d="output/tests/raycast-z80-address/$case/z80"
        foreach($name in @('RAYCAST.COM','RAYCAST.map','RAYBENCH.COM','RAYBENCH.map','RAYENG.OVL','RAYMENU.OVL','raycast-build/RAYENG.map','sdcard.img')) {
            $path="$d/$name";$artifacts+=[pscustomobject]@{build=$case;file=$path;bytes=(Get-Item $path).Length;sha256=(Get-FileHash $path -Algorithm SHA256).Hash}
        }
    }
    if($timing.Count -ne 24 -or $costs.Count -ne 360){throw 'Incomplete benchmark or phase records'}
    foreach($case in @('baseline','queue-ready')) {
        foreach($mode in @('80','40','40R')) {
            $log="output/logs/raycast-z80-address-$case-$mode-scenes.log"
            foreach($line in Get-Content $log) {
                if($line -match '^TAIL cpu=z80 name=(\S+) samples=(\d+) max_cycles=(\d+)') {
                    $scenes+=[pscustomobject]@{build=$case;mode=$mode;scene=$Matches[1];samples=$Matches[2];max_cycles=[long]$Matches[3];ms_10MHz=[long]$Matches[3]/10000;log=$log}
                }
            }
        }
    }
    if($scenes.Count -ne 18){throw 'Incomplete scene records'}
    $timing | Export-Csv docs/games/RAYCAST_Z80_ADDRESS_TIMING.csv -NoTypeInformation
    $costs | Export-Csv docs/games/RAYCAST_Z80_ADDRESS_COST.csv -NoTypeInformation
    $scenes | Export-Csv docs/games/RAYCAST_Z80_ADDRESS_SCENES.csv -NoTypeInformation
    $artifacts | Export-Csv docs/games/RAYCAST_Z80_ADDRESS_ARTIFACTS.csv -NoTypeInformation
    $viewports=@()
    foreach($item in @(@('baseline','output/tests/raycast-z80-address/baseline/z80/frame-z80-start.bmp'),@('selected','output/tests/raycast/frame-z80-start.bmp'))) {
        $bytes=[IO.File]::ReadAllBytes((Join-Path $repo $item[1]));$sha=[Security.Cryptography.SHA256]::Create()
        try{$hash=[BitConverter]::ToString($sha.ComputeHash($bytes,54+64*640*4,288*640*4)).Replace('-','')}finally{$sha.Dispose()}
        $viewports+=[pscustomobject]@{build=$item[0];cpu='z80';viewport_sha256=$hash;file=$item[1]}
    }
    if($viewports[0].viewport_sha256 -ne $viewports[1].viewport_sha256){throw 'Normal viewport mismatch'}
    $viewports | Export-Csv docs/games/RAYCAST_Z80_ADDRESS_VIEWPORT.csv -NoTypeInformation
    if($IncludePhysical) {
        $before=@(Import-Csv output/tests/raycast-z80-address/baseline/physical.csv | Where-Object cpu -eq 'z80')
        $after=@(Import-Csv output/tests/raycast-z80-address/selected-physical.csv | Where-Object cpu -eq 'z80')
        if($before.Count -ne 8 -or $after.Count -ne 8 -or @($after | Where-Object run_complete -ne 'True').Count){throw 'Expected complete physical before/after trials'}
        $physical=@()
        foreach($pair in @(@('baseline',$before),@('selected',$after))) {
            foreach($row in $pair[1]) {$row | Add-Member -NotePropertyName build -NotePropertyValue $pair[0] -Force;$physical+=$row}
        }
        $physical | Export-Csv docs/games/RAYCAST_Z80_ADDRESS_PHYSICAL.csv -NoTypeInformation
    }
    $paths=@((Import-Csv docs/games/RAYCAST_Z80_SPANS_SOURCES.csv).file)
    $paths+=@('src/apps/common/app_platform_vera.h','src/apps/common/app_platform_vera_regs8.c','src/platform/z80/common/vera_regs8_z80.asm','scripts/performance/profile_raycast_z80_next.ps1','scripts/performance/report_raycast_z80_address.ps1')
    $paths | Sort-Object -Unique | ForEach-Object {
        if(Test-Path -LiteralPath $_){[pscustomobject]@{file=$_;sha256=(Get-FileHash -LiteralPath $_ -Algorithm SHA256).Hash}}
    } | Export-Csv docs/games/RAYCAST_Z80_ADDRESS_SOURCES.csv -NoTypeInformation
} finally {Pop-Location}
