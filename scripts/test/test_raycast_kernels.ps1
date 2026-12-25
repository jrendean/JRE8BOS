param([string]$ToolRoot='')
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$rows=@()
Push-Location $repo
try {
    New-Item -ItemType Directory -Force output/logs,output/tests/raycast | Out-Null
    foreach($kernel in @('transfer','address','dda','arithmetic')) {
        $results=@{}
        foreach($backend in @('c','native')) {
            $arguments=@{ToolRoot=$ToolRoot;Kernel=$kernel;Reference=($backend -eq 'c')}
            $lines=@(& (Join-Path $PSScriptRoot 'test_raycast_native.ps1') @arguments)
            $lines | Set-Content "output/logs/raycast-probe-$kernel-$backend.log"
            foreach($line in $lines) {
                if("$line" -match '^PASS: (6502|z80) .*cycles=(\d+)') {
                    $cpu=$Matches[1];$cycles=[long]$Matches[2];$checksum=''
                    if("$line" -match 'checksum=(\d+)'){$checksum=$Matches[1]}
                    $row=[pscustomobject]@{kernel=$kernel;cpu=$cpu;backend=$backend;cycles=$cycles;checksum=$checksum}
                    $rows+=$row;$results["$cpu-$backend"]=$row
                }
            }
        }
        foreach($cpu in @('6502','z80')) {
            $c=$results["$cpu-c"];$native=$results["$cpu-native"]
            if(!$c -or !$native -or $c.checksum -ne $native.checksum){throw "$cpu $kernel result mismatch"}
            if(!($kernel -eq 'arithmetic' -and $cpu -eq 'z80') -and $native.cycles -ge $c.cycles){throw "$cpu $kernel failed its isolated performance gate"}
            Write-Output ("PASS: {0} {1}: C {2}, native {3} cycles" -f $cpu,$kernel,$c.cycles,$native.cycles)
        }
    }
    $rows | Export-Csv output/tests/raycast/kernel-measurements.csv -NoTypeInformation
} finally {Pop-Location}
