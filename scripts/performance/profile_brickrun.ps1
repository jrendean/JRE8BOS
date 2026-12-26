param([ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Label='candidate',
      [string]$NativeRoot='output',[ValidateSet('6502','z80')][string[]]$Machine=@('6502','z80'),
      [string]$BaselineCsv,[switch]$RecordBaseline)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$native=if([IO.Path]::IsPathRooted($NativeRoot)){$NativeRoot}else{Join-Path $repo $NativeRoot}
$root=Join-Path $repo "output/tests/brickrun-pacing/$Label"
New-Item -ItemType Directory -Force $root | Out-Null
$run=Join-Path $root ([guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force $run | Out-Null
$guest=Build-HostGuestHarness -Destination "$run/guest.exe"
$rows=@();$identity=@()
$reference=if($BaselineCsv){@(Import-Csv $BaselineCsv)}else{@()}
foreach($cpu in $Machine) {
    $log=Join-Path $run "$cpu.log"
    & (Join-Path $repo 'tests/basic/smoke.ps1') -Executable $guest -NativeRoot $native -Machine $cpu -Case brickrun-budget *> $log
    $lines=@(Get-Content $log | Where-Object {$_ -like 'BR_BUDGET,*'} | ForEach-Object {$_.Substring(10)})
    if(!$lines.Count){throw "No BRICKRUN budget rows for $cpu; see $log"}
    $sample=@($lines | ConvertFrom-Csv -Header CPU,Scenario,Cycles,Input,Model,Paint,Audio,Wait,Scene,Other,ModelHash,BitmapHash)
    foreach($row in $sample) {
        $work=[long]$row.Cycles-[long]$row.Wait
        $row | Add-Member -NotePropertyName Work -NotePropertyValue $work
        # Cycles at 10 MHz; these are bounded probe gates, not an exhaustive
        # worst-case FPS proof. Scene paints have their own, much larger budget.
        $limit=switch -Regex ($row.Scenario) {
            '^flight$' {60000;break}; '^wall$' {80000;break}
            '^brick-' {180000;break}; '^burst-' {500000;break}
            '^input-burst$' {270000;break}
            '^carry-health$' {220000;break}
            '^defensive-carry$' {330000;break}
            '^(level|game-over|victory)$' {18000000;break}
            default {300000}
        }
        if(!$RecordBaseline -and $work -gt $limit){throw "$cpu $($row.Scenario) work $work exceeds $limit cycles; see $log"}
        if($BaselineCsv) {
            $match=@($reference | Where-Object {$_.CPU -eq $cpu -and $_.Scenario -eq $row.Scenario})
            if($match.Count -ne 1 -or $match[0].ModelHash -ne $row.ModelHash -or $match[0].BitmapHash -ne $row.BitmapHash){throw "$cpu $($row.Scenario) differs from baseline model/bitmap; see $log"}
        }
    }
    $rows+=$sample
    $identity+=[pscustomobject]@{CPU=$cpu;Bytes=(Get-Item "$native/$cpu/BRICKRUN.COM").Length;SHA256=(Get-FileHash "$native/$cpu/BRICKRUN.COM").Hash;Log=$log}
    $play=@($sample | Where-Object {$_.Scenario -notin @('level','game-over','victory')})
    $worst=$play | Sort-Object {[long]$_.Work} -Descending | Select-Object -First 1
    Write-Output "PASS: $cpu $($sample.Count) probes; largest sampled play work $($worst.Scenario) = $($worst.Work) cycles (wait excluded)"
}
$rows | Export-Csv (Join-Path $root 'cycles.csv') -NoTypeInformation
$identity | Export-Csv (Join-Path $root 'artifacts.csv') -NoTypeInformation
Write-Output "Profile evidence: $root"
