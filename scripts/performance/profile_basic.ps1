[CmdletBinding()]
param([ValidateSet('6502','z80')][string[]]$Machine=@('6502','z80'),
      [string]$BasicRoot,[string]$Executable,[switch]$IncludeDevice,[switch]$Warm,[switch]$IncludeStrings,
      [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Label='current')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
if(!$BasicRoot){$BasicRoot=Join-Path $repoRoot 'output'}
$BasicRoot=(Resolve-Path -LiteralPath $BasicRoot).Path
if(!$Executable){$Executable=Join-Path $repoRoot 'output/tests/basic/basic-guest.exe'}
$resultRoot=Join-Path $repoRoot 'output/tests/basic/performance'
New-Item -ItemType Directory -Force -Path $resultRoot | Out-Null
$previousTiming=$env:JRE8BOS_BASIC_TIMING; $previousProfile=$env:JRE8BOS_BASIC_PROFILE_ROOT
$results=@(); $transfers=@(); $entries=@()
try {
    $env:JRE8BOS_BASIC_TIMING='1'; $env:JRE8BOS_BASIC_PROFILE_ROOT=$BasicRoot
    foreach($board in $Machine) {
        $log=Join-Path $resultRoot "$Label-$board.log"
        $cases=@($(if($Warm){'performance-warm'}else{'performance'})); if($IncludeDevice){$cases+='performance-device'}; if($IncludeStrings){$cases+='performance-strings'}
        $append=$false
        foreach($case in $cases) {
            & (Join-Path $repoRoot 'tests/basic/smoke.ps1') -Executable $Executable -BasicRoot $BasicRoot -SystemRoot $BasicRoot -Case $case -Machine $board | Tee-Object -FilePath $log -Append:$append
            $append=$true
        }
        $workload=''; $step=$null; $reportedStep=$null
        foreach($line in Get-Content -LiteralPath $log) {
            if($line -match '^WORKLOAD (\w+)$'){$workload=$Matches[1]}
            elseif($line -match '^STEP ') {
                $step=$null; $reportedStep=$null
                if($line -match '^STEP (RUN|PRINT 1:PRINT 2:PRINT 3): cycles=(\d+) sd_reads=(\d+)') {
                    $step=@{CPU=$board;Label=$Label;Workload=$workload;Cycles=[long]$Matches[2];SdReads=[long]$Matches[3]}
                }
            } elseif($step -and $line -match '^ATTRIBUTION ') {
                foreach($pair in [regex]::Matches($line,'(\w+)=(\d+)')){$step[$pair.Groups[1].Value]=[long]$pair.Groups[2].Value}
                $total=0L
                foreach($key in @($step.Keys)) { if($key -match '_cycles$') { $total+=$step[$key] } }
                if($total -ne $step.Cycles){throw "Cycle attribution mismatch: $board $workload"}
                if($workload -match '_warm$' -and $step.SdReads -ne 0){throw "Warm workload read SD: $board $workload"}
                $reportedStep=[pscustomobject]$step; $results+=$reportedStep; $step=$null
            } elseif($reportedStep -and $line -match '^TRANSFER from=(\w+) to=(\w+) mode=(\w+) calls=(\d+) cycles=(\d+) read_bytes=(\d+) write_bytes=(\d+)$') {
                $transfers+=[pscustomobject]@{CPU=$board;Label=$Label;Workload=$reportedStep.Workload;From=$Matches[1];To=$Matches[2];Mode=$Matches[3];Calls=[long]$Matches[4];Cycles=[long]$Matches[5];ReadBytes=[long]$Matches[6];WriteBytes=[long]$Matches[7]}
            } elseif($reportedStep -and $line -match '^ENTRY module=(\w+) function=(\w+) calls=(\d+)$') {
                $entries+=[pscustomobject]@{CPU=$board;Label=$Label;Workload=$reportedStep.Workload;Module=$Matches[1];Function=$Matches[2];Calls=[long]$Matches[3]}
            }
        }
        $expected=5; if($Warm){$expected+=4}; if($IncludeDevice){$expected+=2}; if($IncludeStrings){$expected+=2}
        if(@($results | Where-Object CPU -eq $board).Count -ne $expected){throw "Incomplete profile for $board"}
        foreach($row in $results | Where-Object CPU -eq $board) {
            $edges=@($transfers | Where-Object { $_.CPU -eq $board -and $_.Workload -eq $row.Workload })
            if(!$edges.Count -or ($edges | Measure-Object Cycles -Sum).Sum -gt $row.Cycles){throw "Invalid transfer profile: $board $($row.Workload)"}
            foreach($edge in $edges | Where-Object Mode -eq 'cache') {
                $bytes=(Get-Item -LiteralPath (Join-Path $BasicRoot "$board/$($edge.To).OVL")).Length-20
                $image=[IO.File]::ReadAllBytes((Join-Path $BasicRoot "$board/$($edge.To).OVL"))
                if($edge.To -eq 'BASIC' -and $image[4] -ge 17) {
                    # Engine prefix reuse is independently checked by the module
                    # fixture. Trace counters still bound every completed read.
                    if($edge.ReadBytes -lt 256*$edge.Calls -or $edge.ReadBytes -gt $bytes*$edge.Calls -or $edge.WriteBytes -ne 0){throw "Engine prefix transfer mismatch: $board $($row.Workload)"}
                } elseif($edge.ReadBytes -ne $bytes*$edge.Calls -or $edge.WriteBytes -ne 0){throw "Cached payload mismatch: $board $($row.Workload) $($edge.To)"}
            }
        }
    }
    $csv=Join-Path $resultRoot "$Label.csv"
    $results | Select-Object CPU,Label,Workload,Cycles,SdReads,load_cycles,load_calls,bank_cycles,bank_calls,expression_cycles,expression_calls,cache_cycles,cache_calls,input_cycles,input_calls,prepare_cycles,prepare_calls,resident_bank_cycles,resident_bank_calls,cache_bank_cycles,cache_bank_calls,mapped_read_bytes,mapped_write_bytes,other_cycles | Export-Csv -LiteralPath $csv -NoTypeInformation
    Write-Output "BASIC profile: $csv"
    $transfers | Export-Csv -LiteralPath (Join-Path $resultRoot "$Label-transitions.csv") -NoTypeInformation
    $entries | Export-Csv -LiteralPath (Join-Path $resultRoot "$Label-entries.csv") -NoTypeInformation
} finally {
    $env:JRE8BOS_BASIC_TIMING=$previousTiming; $env:JRE8BOS_BASIC_PROFILE_ROOT=$previousProfile
}
