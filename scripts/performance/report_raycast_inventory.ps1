# Summarize identified snapshots; never substitutes current output for baseline.
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
Push-Location $repo
try {
    $rows=@();$tails=@();$artifacts=@();$viewports=@()
    foreach($case in @('baseline','selected')) {
        foreach($mode in @('80','40','40R')) {
            foreach($cpu in @('6502','z80')) {
                $log="output/logs/raycast-inventory-$case-$mode-$cpu-timing.log"
                foreach($line in Get-Content $log) {
                    if($line -match '^(FRAME|TURN|WARM) cpu=\S+ movement_cycles=(\d+)') {
                        $rows+=[pscustomobject]@{build=$case;cpu=$cpu;mode=$mode;phase=$Matches[1];cycles=[long]$Matches[2];ms_10MHz=[long]$Matches[2]/10000;log=$log}
                    }
                }
                $log="output/logs/raycast-inventory-$case-$mode-$cpu-scenes.log"
                foreach($line in Get-Content $log) {
                    if($line -match '^TAIL cpu=\S+ name=(\S+) samples=(\d+) max_cycles=(\d+)') {
                        $tails+=[pscustomobject]@{build=$case;cpu=$cpu;mode=$mode;scene=$Matches[1];samples=$Matches[2];max_cycles=[long]$Matches[3];ms_10MHz=[long]$Matches[3]/10000;log=$log}
                    }
                }
            }
        }
        foreach($cpu in @('6502','z80')) {
            $d="output/tests/raycast-inventory/$case/$cpu"
            foreach($name in @('RAYCAST.COM','RAYENG.OVL','RAYMENU.OVL','RAYCAST.map','raycast-build/RAYENG.map','sdcard.img')) {
                $path="$d/$name";$item=Get-Item $path
                $artifacts+=[pscustomobject]@{build=$case;cpu=$cpu;file=$path;bytes=$item.Length;sha256=(Get-FileHash $path -Algorithm SHA256).Hash}
            }
            # Exporter is fixed top-down BGRA, 640x480. Logical viewport rows
            # 32..175 become display rows 64..351 at the established 2x scale.
            $path="$d/frame-$cpu-start.bmp";$bmp=[IO.File]::ReadAllBytes((Join-Path $repo $path))
            $sha=[Security.Cryptography.SHA256]::Create()
            try{$hash=[BitConverter]::ToString($sha.ComputeHash($bmp,54+64*640*4,288*640*4)).Replace('-','')}finally{$sha.Dispose()}
            $viewports+=[pscustomobject]@{build=$case;cpu=$cpu;viewport_sha256=$hash;file=$path}
        }
    }
    $rows | Export-Csv docs/games/RAYCAST_INVENTORY_TIMING.csv -NoTypeInformation
    $tails | Export-Csv docs/games/RAYCAST_INVENTORY_SCENES.csv -NoTypeInformation
    $artifacts | Export-Csv docs/games/RAYCAST_INVENTORY_ARTIFACTS.csv -NoTypeInformation
    $viewports | Export-Csv docs/games/RAYCAST_INVENTORY_VIEWPORT.csv -NoTypeInformation
    $physical='output/logs/raycast-inventory-physical-lifecycle.json'
    if(Test-Path $physical) {
        $boards=Get-Content $physical -Raw | ConvertFrom-Json
        $physicalRows=@(foreach($board in $boards) {
            [pscustomobject]@{cpu=$board.cpu;port=$board.port;baud=$board.baud;staged_headers_checked=$board.staged_headers_checked;launches=$board.exit_console_ms.Count;q_return_ms=$board.exit_console_ms[0];ctrl_c_return_ms=$board.exit_console_ms[1];scope=$board.scope;log=$physical}
        })
        $physicalRows | Export-Csv docs/games/RAYCAST_INVENTORY_PHYSICAL.csv -NoTypeInformation
    }
    $sources=@(Get-ChildItem src/apps/games/raycast,tests/games/raycast -File -Recurse)
    $sources+=@(Get-ChildItem src/platform/6502/app,src/platform/z80/app -File | Where-Object Name -Like 'raycast*')
    $sources+=@(Get-Item makefile;Get-ChildItem scripts -File | Where-Object Name -Match 'raycast')
    $sources | Sort-Object FullName -Unique | ForEach-Object {
        [pscustomobject]@{file=$_.FullName.Substring($repo.Length+1).Replace('\','/');sha256=(Get-FileHash $_.FullName -Algorithm SHA256).Hash}
    } | Export-Csv docs/games/RAYCAST_INVENTORY_SOURCES.csv -NoTypeInformation
} finally {Pop-Location}
