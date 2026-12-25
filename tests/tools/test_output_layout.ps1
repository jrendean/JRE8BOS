$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$work=Join-Path $repo ('output/tests/output-layout/'+[guid]::NewGuid().ToString('N'))
$mock=Join-Path $work 'output with spaces'
$organizer=Join-Path $repo 'scripts/utils/organize_output.ps1'
function Check([bool]$condition,[string]$message){if(!$condition){throw $message}}
function Put([string]$path,[string]$data){
    New-Item -ItemType Directory -Force -Path (Split-Path $path -Parent) | Out-Null
    [IO.File]::WriteAllText($path,$data)
}
Put "$mock/sd/GAMES/KEEP.CFG" 'user settings'
Put "$mock/rom/6502/rom_burn.bin" 'ROM sentinel'
Put "$mock/6502/system.bin" 'build sentinel'
Put "$mock/attiny/main.hex" 'firmware sentinel'
Put "$mock/images/6502/sdcard.img" 'managed image sentinel'
Put "$mock/images/6502/sdcard.img.source.json" 'managed image metadata'
Put "$mock/build.log" 'new log'
Put "$mock/build-001.log" 'other root log'
Put "$mock/logs/build.log" 'existing log'
Put "$mock/receive.err" 'error capture'
Put "$mock/probe code.c" 'old probe'
Put "$mock/old experiment/data.bin" 'new experiment'
Put "$mock/experiments/old experiment/data.bin" 'existing experiment'
$before=@(Get-ChildItem -LiteralPath $mock -Recurse -File | ForEach-Object {(Get-FileHash -LiteralPath $_.FullName).Hash})
& $organizer -OutputRoot $mock -WhatIf
Check (Test-Path -LiteralPath "$mock/build.log") 'WhatIf moved a file'
Check (!(Test-Path -LiteralPath "$mock/README.md")) 'WhatIf wrote a README'
& $organizer -OutputRoot $mock
$after=@(Get-ChildItem -LiteralPath $mock -Recurse -File | ForEach-Object {(Get-FileHash -LiteralPath $_.FullName).Hash})
foreach($hash in $before){Check ($hash -in $after) 'Original file content lost'}
Check ([IO.File]::ReadAllText("$mock/logs/build.log") -eq 'existing log') 'Existing log overwritten'
Check ([IO.File]::ReadAllText("$mock/experiments/old experiment/data.bin") -eq 'existing experiment') 'Directories merged or overwritten'
Check (Test-Path -LiteralPath "$mock/experiments/loose/probe code.c") 'Loose probe not grouped'
Check (Test-Path -LiteralPath "$mock/sd/GAMES/KEEP.CFG") 'Deployment files moved'
Check (Test-Path -LiteralPath "$mock/emulator/images/6502/sdcard.img") 'Managed image not moved under emulator'
Check (Test-Path -LiteralPath "$mock/emulator/images/6502/sdcard.img.source.json") 'Managed image metadata not moved'
Check (@(Get-ChildItem -LiteralPath $mock -File | Where-Object Name -ne 'README.md').Count -eq 0) 'Root clutter remains'
$journals=@(Get-ChildItem -LiteralPath "$mock/logs" -Filter 'output-organization-*.csv').Count
& $organizer -OutputRoot $mock
Check (@(Get-ChildItem -LiteralPath "$mock/logs" -Filter 'output-organization-*.csv').Count -eq $journals) 'Repeat run was not idempotent'
try {
    & $organizer -OutputRoot (Join-Path $repo 'docs')
    throw 'Organizer accepted a source folder'
} catch {if($_.Exception.Message -notmatch 'confined to repository output'){throw}}

# Exercise flag-sweep routing without compiling or touching real board outputs.
# The fake make rejects missing OUTDIR and any path outside this test's sandbox.
function make {
    $requested=@($args)
    $destination=@($requested | Where-Object {$_ -like 'OUTDIR=*'})
    Check ($destination.Count -eq 1) 'Flag sweep did not pass OUTDIR to make'
    $relative=$destination[0].Substring(7)
    $resolved=if([IO.Path]::IsPathRooted($relative)){$relative}else{Join-Path (Get-Location) $relative}
    Check ($resolved.StartsWith($work+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)) 'Sweep escaped test sandbox'
    $cpu=if($requested[0] -eq 'system_6502'){'6502'}else{'z80'}
    Put (Join-Path $resolved "$cpu/system.bin") ('fake '+($requested -join ' '))
    $global:LASTEXITCODE=0
}
$sweep=Join-Path $repo 'scripts/performance/sweep_compiler_flags.ps1'
$sweepWork=Join-Path $work 'sweep'
New-Item -ItemType Directory -Force -Path $sweepWork | Out-Null
Push-Location -LiteralPath $sweepWork
try {
    & $sweep -Platform 6502 | Out-Null
    & $sweep -Platform z80 -OutDir 'output/experiments/custom-flags' | Out-Null
    Check (Test-Path -LiteralPath 'output/experiments/compiler-flags/6502/system.bin') 'Default experiment output missing'
    Check (Test-Path -LiteralPath 'output/experiments/custom-flags/z80/system.bin') 'Custom experiment output missing'
} finally {Pop-Location}
Write-Host 'PASS: output grouping, collision preservation, WhatIf, repeat run, source-folder guard and flag-sweep routing'
