[CmdletBinding()]
param([ValidateSet('6502','z80')][string[]]$Machine=@('6502','z80'),
      [string]$BasicRoot,[string]$Executable,[switch]$IncludeDevice,[switch]$Warm,
      [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Label='current')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot -Parent
if(!$BasicRoot){$BasicRoot=Join-Path $repoRoot 'output'}
$BasicRoot=(Resolve-Path -LiteralPath $BasicRoot).Path
if(!$Executable){$Executable=Join-Path $repoRoot 'output/tests/basic/basic-guest.exe'}
$resultRoot=Join-Path $repoRoot 'output/tests/basic/performance'
New-Item -ItemType Directory -Force -Path $resultRoot | Out-Null
$previousTiming=$env:JRE8BOS_BASIC_TIMING; $previousProfile=$env:JRE8BOS_BASIC_PROFILE_ROOT
$results=@()
try {
    $env:JRE8BOS_BASIC_TIMING='1'; $env:JRE8BOS_BASIC_PROFILE_ROOT=$BasicRoot
    foreach($board in $Machine) {
        $log=Join-Path $resultRoot "$Label-$board.log"
        $cases=@($(if($Warm){'performance-warm'}else{'performance'})); if($IncludeDevice){$cases+='performance-device'}
        $append=$false
        foreach($case in $cases) {
            & (Join-Path $repoRoot 'tests/basic/smoke.ps1') -Executable $Executable -BasicRoot $BasicRoot -SystemRoot $BasicRoot -Case $case -Machine $board | Tee-Object -FilePath $log -Append:$append
            $append=$true
        }
        $workload=''; $step=$null
        foreach($line in Get-Content -LiteralPath $log) {
            if($line -match '^WORKLOAD (\w+)$'){$workload=$Matches[1]}
            elseif($line -match '^STEP (RUN|PRINT 1:PRINT 2:PRINT 3): cycles=(\d+) sd_reads=(\d+)') {
                $step=@{CPU=$board;Label=$Label;Workload=$workload;Cycles=[long]$Matches[2];SdReads=[long]$Matches[3]}
            } elseif($step -and $line -match '^ATTRIBUTION ') {
                foreach($pair in [regex]::Matches($line,'(\w+)=(\d+)')){$step[$pair.Groups[1].Value]=[long]$pair.Groups[2].Value}
                $total=0L
                foreach($key in @($step.Keys)) { if($key -match '_cycles$') { $total+=$step[$key] } }
                if($total -ne $step.Cycles){throw "Cycle attribution mismatch: $board $workload"}
                if($workload -match '_warm$' -and $step.SdReads -ne 0){throw "Warm workload read SD: $board $workload"}
                $results+=[pscustomobject]$step; $step=$null
            }
        }
        $expected=5; if($Warm){$expected+=4}; if($IncludeDevice){$expected+=2}
        if(@($results | Where-Object CPU -eq $board).Count -ne $expected){throw "Incomplete profile for $board"}
    }
    $csv=Join-Path $resultRoot "$Label.csv"
    $results | Select-Object CPU,Label,Workload,Cycles,SdReads,load_cycles,load_calls,bank_cycles,bank_calls,expression_cycles,expression_calls,cache_cycles,cache_calls,input_cycles,input_calls,prepare_cycles,prepare_calls,resident_bank_cycles,resident_bank_calls,cache_bank_cycles,cache_bank_calls,mapped_read_bytes,mapped_write_bytes,other_cycles | Export-Csv -LiteralPath $csv -NoTypeInformation
    Write-Output "BASIC profile: $csv"
} finally {
    $env:JRE8BOS_BASIC_TIMING=$previousTiming; $env:JRE8BOS_BASIC_PROFILE_ROOT=$previousProfile
}
