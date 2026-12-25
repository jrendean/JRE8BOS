param([switch]$Guest,[ValidateSet('6502','z80')][string[]]$Machine=@('6502','z80'),
      [ValidateRange(1000000,20000000)][long]$ClockHz=10000000,
      [ValidateSet('baseline','speed')][string]$Profile='baseline',[string]$NativeRoot)
$ErrorActionPreference='Stop'
if(!$NativeRoot){$NativeRoot=if($Profile -eq 'speed'){'output/experiments/sieve-speed'}else{'output'}}
$options=if($Profile -eq 'speed'){@{Cc65Options=@('-Oirs','--codesize','200');Z80CodeGoal='speed'}}else{@{}}
$sources=@('tests/sieve/model_test.c','src/apps/diag/app_sieve.c')
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') @options -Name "sieve-c-$Profile" -Sources $sources -Definitions @('app_sieve_native=app_sieve_c') -SymbolPrefix sieve_test -Z80Define SIEVE_Z80_TEST -Z80Optimization 3 -MaxCycles 1000000000
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') @options -Name "sieve-native-$Profile" -Sources $sources -Sources6502 @('src/platform/6502/app/sieve_6502.s') -SourcesZ80 @('src/platform/z80/app/sieve_z80.asm') -Definitions @('SIEVE_NATIVE_TEST') -SymbolPrefix sieve_test -Z80Define SIEVE_Z80_TEST -Z80Optimization 3 -MaxCycles 1000000000
if($Guest) {
    . (Join-Path $PSScriptRoot '../common/toolchain.ps1')
    Enter-HostCompilerEnvironment
    $repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
    Push-Location $repo
    $oldClock=$env:JRE8BOS_SIEVE_HZ
    try {
        & (Join-Path $PSScriptRoot '../build/build_bank_probe.ps1') -Machine $Machine
        $null=Build-HostGuestHarness -Destination "output/tests/sieve-guest.exe"
        $env:JRE8BOS_SIEVE_HZ="$ClockHz"
        & (Join-Path $repo 'tests/basic/smoke.ps1') -Executable output/tests/sieve-guest.exe -NativeRoot $NativeRoot -Machine $Machine -Case sieve
    } finally {$env:JRE8BOS_SIEVE_HZ=$oldClock;Pop-Location}
}
