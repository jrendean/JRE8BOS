param([ValidateSet('6502','z80')][string[]]$Machine=@('6502','z80'),[string]$ResumeRoot,[string]$Executable)
$ErrorActionPreference='Stop'
$repoRoot=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$revision=(& git -C $repoRoot rev-parse HEAD).Trim()
$runRoot=if($ResumeRoot){(Resolve-Path -LiteralPath $ResumeRoot).Path}else{Join-Path $repoRoot ('output/tests/basic/release/'+[guid]::NewGuid().ToString('N'))}
$candidate=Join-Path $runRoot 'candidate'
$files=@('BASIC.COM','BASIC.OVL','BASICCTL.OVL','BASICDEV.OVL','BASICIO.OVL','BASICSTR.OVL','BASICMEM.OVL','BASICFIL.OVL','BASICEXT.OVL','BASICRTC.OVL','BASICNUM.OVL','FWRITE.OVL','system.bin','GAME.COM','TEXTDEMO.COM','SFXDEMO.COM')
$manifest=@()
if($ResumeRoot) {
    if((Get-Content (Join-Path $runRoot 'revision.txt')).Trim() -ne $revision) { throw 'Resume revision differs' }
    $manifest=@(Import-Csv (Join-Path $runRoot 'manifest.csv'))
} else { foreach($cpu in $Machine) {
    $destination=Join-Path $candidate $cpu
    New-Item -ItemType Directory -Force -Path $destination | Out-Null
    foreach($file in $files) {
        $path=Join-Path $destination $file
        Copy-Item -LiteralPath (Join-Path $repoRoot "output/$cpu/$file") -Destination $path
        $manifest += [pscustomobject]@{CPU=$cpu;File=$file;Bytes=(Get-Item $path).Length;SHA256=(Get-FileHash $path).Hash}
    }
}
}
foreach($entry in $manifest) {
    if((Get-FileHash (Join-Path $candidate ($entry.CPU+'/'+$entry.File))).Hash -ne $entry.SHA256) { throw 'Candidate manifest mismatch' }
}
$manifest | Export-Csv (Join-Path $runRoot 'manifest.csv') -NoTypeInformation
Set-Content (Join-Path $runRoot 'revision.txt') $revision
$cases=@('gw-baseline','gw-real','gw-cells','gw-fields','gw-steps','gw-convert','gw-round','gw-source','gw-print','gw-integer','gw-loops','gw-names','gw-bases','gw-storage','gw-demo','lcd','rtc','effects','c-effects','audio-fixtures','graphics-resources','math','gw-output','channels','channels-break','dispatch','normal','flow','io','string-data','files','arrays','array-write','string-commit','batch-script','strings','string-input','functions','conversions','string-depth','extended-strings','devices','conditionals','services','controls','controls-steady','controls-long','controls-cold-long','controls-sustained','retention-overflow','loss-burst','adapter-recovery','transport','graphics-text','graphics-print','sprites','multi-sprites','c-game','c-text','device-batch','memory-context','stack-stress','print-speed')
foreach($module in @('engine','num','ctl','dev','io','str','ext','mem','fil','writer')) {
    foreach($fault in @('missing','corrupt','wrongcpu','truncated','oldversion')) { $cases += "$module-$fault" }
}
$previousStack=$env:JRE8BOS_BASIC_STACK
$results=@()
if($ResumeRoot -and (Test-Path (Join-Path $runRoot 'results.csv'))) { $results=@(Import-Csv (Join-Path $runRoot 'results.csv')) }
try {
    $env:JRE8BOS_BASIC_STACK='1'
    foreach($cpu in $Machine) {
        foreach($case in $cases) {
            if($results | Where-Object { $_.CPU -eq $cpu -and $_.Case -eq $case -and $_.Result -eq 'PASS' }) { continue }
            $results=@($results | Where-Object { $_.CPU -ne $cpu -or $_.Case -ne $case })
            $log=Join-Path $runRoot "$cpu-$case.log"
            Write-Host "RELEASE $cpu $case"
            $timer=[Diagnostics.Stopwatch]::StartNew()
            try {
                & (Join-Path $repoRoot 'tests/basic/smoke.ps1') -BasicRoot $candidate -SystemRoot $candidate -Executable $Executable -Machine $cpu -Case $case *> $log
            } catch {
                ($_ | Out-String) | Add-Content -LiteralPath $log
                $results += [pscustomobject]@{CPU=$cpu;Case=$case;Seconds=$timer.Elapsed.TotalSeconds;Result='FAIL'}
                $results | Export-Csv (Join-Path $runRoot 'results.csv') -NoTypeInformation
                Write-Warning "FAILED $cpu $case; see $log"
                continue
            }
            $timer.Stop()
            $results += [pscustomobject]@{CPU=$cpu;Case=$case;Seconds=$timer.Elapsed.TotalSeconds;Result='PASS'}
            $results | Export-Csv (Join-Path $runRoot 'results.csv') -NoTypeInformation
        }
    }
    foreach($entry in $manifest) {
        if((Get-FileHash (Join-Path $candidate ($entry.CPU+'/'+$entry.File))).Hash -ne $entry.SHA256) { throw 'Candidate changed during acceptance' }
    }
    Get-ChildItem $runRoot -Filter '*.log' | Select-String '^STACK ' | ForEach-Object { $_.Filename+': '+$_.Line } | Set-Content (Join-Path $runRoot 'stacks.txt')
    if($results | Where-Object { $_.Result -eq 'FAIL' }) { throw "Release failures recorded in $runRoot/results.csv" }
    Write-Host "PASS: $($results.Count) release guests; candidate hashes unchanged"
} finally {
    $env:JRE8BOS_BASIC_STACK=$previousStack
    Write-Host "Release evidence: $runRoot"
}
