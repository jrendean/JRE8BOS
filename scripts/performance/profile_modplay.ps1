param(
    [Parameter(Mandatory=$true)][ValidateSet('6502','z80')][string]$Machine,
    [ValidateRange(0,128)][int]$Rate=0,
    [ValidateSet(0,1)][int]$Shift=1,
    [switch]$Quiet,
    [switch]$Refill
)
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
. (Join-Path $repo 'scripts/common/toolchain.ps1')
$previousProfile=$env:JRE8BOS_MOD_PROFILE
$previousQuiet=$env:JRE8BOS_MOD_QUIET
$previousRefill=$env:JRE8BOS_MOD_REFILL
Push-Location $repo
try {
    Enter-HostCompilerEnvironment
    $Machine=$Machine.ToLowerInvariant()
    if(!$Rate){$Rate=if($Machine -eq '6502'){52}else{24}}
    # Private output and map per run. Reuse the built OS, ROM and overlays.
    $dir='output/tests/mod-profile/'+[guid]::NewGuid().ToString('N')
    $null=New-Item -ItemType Directory "$dir/$Machine"
    foreach($module in 'FPICK.OVL','PCMGAIN.OVL'){
        Copy-Item "output/$Machine/$module" "$dir/$Machine"
    }
    $defs=(Select-String '^APP_DEFS_MODPLAY = (.+)' Makefile).Matches[0].Groups[1].Value
    if($defs -notmatch 'APP_MOD_PREPARE_SHIFT=1\b'){throw 'Check MODPLAY preparation defaults'}
    $defs=($defs -replace 'APP_MOD_PREPARE_SHIFT=1',"APP_MOD_PREPARE_SHIFT=$Shift")+" -DMODPLAY_RATE=$Rate"
    & make "OUTDIR=$dir" "APP_DEFS_MODPLAY=$defs" -o system_$Machine -o file_picker_$Machine "app_${Machine}_MODPLAY"
    if($LASTEXITCODE){throw "MODPLAY build failed for $Machine"}
    $guest=Build-HostGuestHarness -Destination "$dir/profile.exe"
    $env:JRE8BOS_MOD_PROFILE='1'
    $env:JRE8BOS_MOD_QUIET=if($Quiet){'1'}else{$null}
    $env:JRE8BOS_MOD_REFILL=if($Refill){'1'}else{$null}
    & ./tests/basic/smoke.ps1 -Executable $guest -NativeRoot $dir -Machine $Machine -Case modplay |
        Tee-Object -Variable trace
    $line=$trace | Where-Object {$_ -like 'MODPROFILE *'}
    $expected=& ./tests/mod/reference_probe.ps1 -Stress -Rate $Rate -Shift $Shift
    if(!$line -or $line -notlike "* rate=$Rate shift=$Shift bytes=$($expected.Bytes) hash=$($expected.Hash) *"){
        throw "Output disagrees with STRESS reference $($expected.Hash)"
    }
    if($line -notmatch ' fifo=[1-9]\d* .* empty_syncs=0 '){throw 'Audio FIFO drained during playback'}
    "MODPLAY bytes=$((Get-Item "$dir/$Machine/MODPLAY.COM").Length) quiet=$Quiet refill=$Refill artifacts=$dir"
} finally {
    $env:JRE8BOS_MOD_PROFILE=$previousProfile
    $env:JRE8BOS_MOD_QUIET=$previousQuiet
    $env:JRE8BOS_MOD_REFILL=$previousRefill
    Pop-Location
}
