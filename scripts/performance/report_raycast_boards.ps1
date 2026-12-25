param([switch]$IncludePhysical)
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
Push-Location $repo
try {
    $rows=@();$artifacts=@()
    foreach($cpu in @('6502','z80')) {
        foreach($line in Get-Content "output/logs/raycast-board-$cpu-emulator.log") {
            if($line -match '^BOARD cpu=\S+ id=(\d+) mode=(\S+) phase=(\S+) cycles=(\d+) frames=(\d+) steps=(\d+) video=(\d+) health=(\d+)') {
                $rows+=[pscustomobject]@{cpu=$cpu;trial=$Matches[1];mode=$Matches[2];phase=$Matches[3];cycles=[long]$Matches[4];frames=[int]$Matches[5];steps=$Matches[6];video=$Matches[7];health=$Matches[8];ms_10MHz=[long]$Matches[4]/10000;ms_per_frame_10MHz=[Math]::Round(([long]$Matches[4]/10000/[int]$Matches[5]),3)}
            }
        }
        foreach($name in @('RAYBENCH.COM','RAYBENCH.map','RAYCAST.COM','RAYENG.OVL','RAYMENU.OVL')) {
            $path="output/$cpu/$name"
            $artifacts+=[pscustomobject]@{cpu=$cpu;file=$path;bytes=(Get-Item $path).Length;sha256=(Get-FileHash $path -Algorithm SHA256).Hash}
        }
        $path="output/emulator/images/$cpu/sdcard.img"
        $artifacts+=[pscustomobject]@{cpu=$cpu;file=$path;bytes=(Get-Item $path).Length;sha256=(Get-FileHash $path -Algorithm SHA256).Hash}
    }
    if($rows.Count -ne 16){throw 'Expected 16 validated emulator trial records'}
    $rows | Export-Csv docs/games/RAYCAST_BOARD_EMULATOR.csv -NoTypeInformation
    $artifacts | Export-Csv docs/games/RAYCAST_BOARD_ARTIFACTS.csv -NoTypeInformation
    if($IncludePhysical) {
        $physical=@(Import-Csv output/logs/raycast-board-physical.csv)
        if($physical.Count -ne 16 -or @($physical | Where-Object run_complete -ne 'True').Count){throw 'Expected two complete physical runs'}
        $physical | Export-Csv docs/games/RAYCAST_BOARD_PHYSICAL.csv -NoTypeInformation
    }
    $paths=@((Import-Csv docs/games/RAYCAST_INVENTORY_SOURCES.csv).file)
    $paths+=@('src/apps/games/raycast/board_bench.inc','src/apps/common/app_serial_debug.c','src/apps/common/app_serial_debug.h','src/apps/common/app_platform_serial.c','src/apps/common/app_platform_serial.h','scripts/common/raycast_serial.ps1','scripts/test/test_raycast_board_bench.ps1','scripts/performance/profile_raycast_boards.ps1','scripts/performance/report_raycast_boards.ps1')
    $paths | Sort-Object -Unique | ForEach-Object {
        if(Test-Path -LiteralPath $_){[pscustomobject]@{file=$_;sha256=(Get-FileHash -LiteralPath $_ -Algorithm SHA256).Hash}}
    } | Export-Csv docs/games/RAYCAST_BOARD_SOURCES.csv -NoTypeInformation
} finally {Pop-Location}
