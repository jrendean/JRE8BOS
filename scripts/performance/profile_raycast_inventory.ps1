param([switch]$Snapshot,[switch]$Scenarios,[switch]$Tiles,[string[]]$Case=@('baseline','selected'))
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$root=Join-Path $repo 'output/tests/raycast-inventory'
Push-Location $repo
try {
    if($Tiles -and !$Scenarios){throw 'Use -Tiles with -Scenarios and a 40T build'}
    $modes=if($Tiles){@('40','40T')}else{@('80','40','40R')}
    if($Snapshot) {
        foreach($cpu in @('6502','z80')) {
            $d=Join-Path $root "selected/$cpu"
            New-Item -ItemType Directory -Force "$d/raycast-build" | Out-Null
            foreach($file in @('RAYCAST.COM','RAYCAST.map','RAYENG.OVL','RAYMENU.OVL')){Copy-Item "output/$cpu/$file" $d}
            Copy-Item "output/$cpu/raycast-build/RAYENG.map" "$d/raycast-build"
            Copy-Item "output/emulator/images/$cpu/sdcard.img" $d
        }
    }
    $exe=Build-HostGuestHarness -Source tests/games/raycast/guest.c -Destination "$root/guest.exe"
    if($Scenarios){$env:JRE8BOS_RAYCAST_SCENARIOS=1}else{$env:JRE8BOS_RAYCAST_COST=1}
    foreach($name in $Case) {
        foreach($mode in $modes) {
            if($mode -eq '40'){$env:JRE8BOS_RAYCAST_DETAIL40=1}
            if($mode -eq '40T'){$env:JRE8BOS_RAYCAST_DETAIL40T=1}
            if($mode -eq '40R'){$env:JRE8BOS_RAYCAST_RESPONSIVE=1}
            try {
                foreach($cpu in @('6502','z80')) {
                    $d=Join-Path $root "$name/$cpu"
                    $suffix=if($Scenarios){'scenes'}else{'timing'}
                    $log="output/logs/raycast-inventory-$name-$mode-$cpu-$suffix.log"
                    & $exe $cpu "output/rom/$cpu/rom_burn.bin" "$d/sdcard.img" "$d/RAYCAST.map" "$d/frame" *> $log
                    if($LASTEXITCODE){throw "Profile failed: $log"}
                    Write-Output "PASS $name $mode $cpu $suffix"
                }
            } finally {Remove-Item Env:JRE8BOS_RAYCAST_DETAIL40,Env:JRE8BOS_RAYCAST_DETAIL40T,Env:JRE8BOS_RAYCAST_RESPONSIVE -ErrorAction SilentlyContinue}
        }
    }
} finally {
    Remove-Item Env:JRE8BOS_RAYCAST_COST,Env:JRE8BOS_RAYCAST_SCENARIOS -ErrorAction SilentlyContinue
    Pop-Location
}
