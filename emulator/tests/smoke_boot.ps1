[CmdletBinding()]
param([string]$Executable, [ValidateSet('6502','z80','all')][string]$Machine='6502')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
if(!$Executable) { $Executable=Join-Path $repoRoot 'output/emulator/msvc/jre8emu.exe' }
$Executable=(Resolve-Path -LiteralPath $Executable).Path
$runRoot=Join-Path $repoRoot ('output/emulator/smoke/'+[guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $runRoot -Force | Out-Null
function TestBoard([string]$board) {
$runRoot=Join-Path $runRoot $board
New-Item -ItemType Directory -Path $runRoot -Force | Out-Null
$rom=Join-Path $repoRoot "output/rom/$board/rom_burn.bin"
$source=Join-Path $repoRoot "output/sd/$board"
$frequency='1000000'; $cycles='80000000'; $start='40000'
if($board -eq 'z80') { $frequency='4000000'; $cycles='160000000'; $start='20000' }
$image=Join-Path $runRoot 'sdcard.img'
$repeat=Join-Path $runRoot 'repeat.img'
$imageBuilder=Join-Path $repoRoot 'scripts/build/create_sd_image.ps1'
& $imageBuilder -Source $source -Destination $image | Out-Null
& $imageBuilder -Source $source -Destination $repeat | Out-Null
$before=(Get-FileHash -LiteralPath $image -Algorithm SHA256).Hash
if($before -ne (Get-FileHash -LiteralPath $repeat -Algorithm SHA256).Hash) { throw 'Image generation was not deterministic.' }
function RunCase([string]$name,[string]$command,[string[]]$patterns) {
    $capture=Join-Path $runRoot ($name+'.serial')
    $argsList=@('--machine',$board,'--rom',$rom,'--cpu-hz',$frequency,'--cycles',$cycles,
        '--sd-image',$image,'--serial-out',$capture)
    if($command) {
        $inputPath=Join-Path $runRoot ($name+'.input')
        [IO.File]::WriteAllBytes($inputPath,[Text.Encoding]::ASCII.GetBytes($command+"`r"))
        $argsList+=@('--serial-in',$inputPath,'--serial-start-ms',$start)
    }
    & $Executable @argsList | Out-Null
    if($LASTEXITCODE -ne 0) { throw "Emulator failed: $name" }
    $text=[IO.File]::ReadAllText($capture)
    foreach($pattern in $patterns) {
        if($text -notmatch $pattern) { throw "Missing output in ${name}: $pattern" }
    }
    if($text -match 'Boot FAT:|FAIL|ERR:') { throw "Guest reported failure in ${name}: $text" }
    Write-Output "PASS: $board $name"
}
RunCase 'shell' '' @('JRE8BOS','Loading SYSTEM.BIN','A:\\>')
$rootEntries = @(Get-ChildItem -LiteralPath $source).Count
RunCase 'directory' 'DIR' @('STAGE0.BIN','SYSTEM.BIN','GAMES',"\b$rootEntries entries\b")
if($board -eq '6502') { RunCase 'rtc' 'DATE' @('RTC not found') }
else { RunCase 'rtc' 'DATE' @('Current date is Sat 01-01-2000','Current time is 00:00:') }
RunCase 'banking' 'BANK VERIFY' @('b08 PASS','b1F PASS')
if((Get-FileHash -LiteralPath $image -Algorithm SHA256).Hash -ne $before) { throw 'Read-only base image was modified.' }
Write-Output "PASS: deterministic image generation and base-image preservation; artifacts: $runRoot"
}
if($Machine -eq 'all') { TestBoard '6502'; TestBoard 'z80' } else { TestBoard $Machine }
