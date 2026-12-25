[CmdletBinding()]
param([Parameter(Mandatory=$true)][string]$Archive,[switch]$GuestSmoke)
$ErrorActionPreference='Stop'
$repoRoot=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$archivePath=(Resolve-Path -LiteralPath $Archive).Path
$runRoot=Join-Path $repoRoot ('output/tests/emulator-package/'+[guid]::NewGuid().ToString('N'))
$extract=Join-Path $runRoot 'extracted package with spaces'
Expand-Archive -LiteralPath $archivePath -DestinationPath $extract
$roots=@(Get-ChildItem -LiteralPath $extract -Directory)
if($roots.Count -ne 1) { throw 'Expected one package root.' }
$packageRoot=$roots[0].FullName
$required=@('jre8emu.exe','jre8emu-desktop.exe','README.md','run.ps1','build-info.txt',
    'scripts/build/create_sd_image.ps1','emulator/settings.example.ini','THIRD_PARTY.md','LICENSE','COPYRIGHT.md',
    'emulator/README.md','emulator/docs/ACCURACY.md','emulator/docs/DEVICE_REFERENCES.md',
    'emulator/docs/WORK_STATUS.md','emulator/docs/DELIVERY.md',
    'emulator/docs/CPU_SELECTION.md','emulator/docs/CPU_CONFORMANCE.md','emulator/docs/TERMINAL.md',
    'emulator/docs/INPUT_BINDINGS.md','emulator/docs/VECTOR_TESTS.md',
    'emulator/docs/ADAPTER_FIRMWARE.md','emulator/docs/AUDIO_RTL.md','emulator/docs/GRAPHICS_RTL.md',
    'emulator/docs/FX_RTL.md','emulator/docs/R48_PROFILE.md','emulator/docs/Z80_VERA_READS.md','emulator/third_party/chips/LICENSE',
    'emulator/third_party/chips/README.md','emulator/third_party/chips/w65c02.h',
    'emulator/third_party/chips/z80.h','emulator/third_party/vera-reference/LICENSE',
    'emulator/third_party/vera-reference/README.md',
    'emulator/third_party/adafruit-font/LICENSE','emulator/third_party/adafruit-font/README.md',
    'emulator/third_party/adafruit-font/glcdfont.c')
foreach($relative in $required) {
    if(!(Test-Path -LiteralPath (Join-Path $packageRoot $relative) -PathType Leaf)) { throw "Missing package file: $relative" }
}
if(@(Get-ChildItem -LiteralPath $packageRoot -Recurse -File).Count -ne $required.Count) {
    throw 'Unexpected payload: packages must not contain guest images, settings or build products.'
}
foreach($relative in @('THIRD_PARTY.md','LICENSE','COPYRIGHT.md','emulator/third_party/adafruit-font/LICENSE',
    'emulator/third_party/adafruit-font/glcdfont.c','emulator/third_party/chips/LICENSE',
    'emulator/third_party/chips/w65c02.h','emulator/third_party/chips/z80.h',
    'emulator/third_party/vera-reference/LICENSE')) {
    if((Get-FileHash -LiteralPath (Join-Path $packageRoot $relative)).Hash -ne
       (Get-FileHash -LiteralPath (Join-Path $repoRoot $relative)).Hash) { throw "Changed notice payload: $relative" }
}
$dumpbin=(Get-Command dumpbin.exe -ErrorAction Stop).Source
foreach($exe in @('jre8emu.exe','jre8emu-desktop.exe')) {
    $imports=& $dumpbin /nologo /dependents (Join-Path $packageRoot $exe)
    if($LASTEXITCODE -ne 0 -or ($imports -join "`n") -match '(?i)(vcruntime|msvcp|ucrtbase|api-ms-win-crt)[^\s]*\.dll') {
        throw "Package requires an external MSVC runtime: $exe"
    }
}
& (Join-Path $PSScriptRoot 'smoke_state.ps1') -Executable (Join-Path $packageRoot 'jre8emu.exe')
if($GuestSmoke) {
    Push-Location -LiteralPath $packageRoot
    try { & (Join-Path $PSScriptRoot 'smoke_desktop.ps1') -Machine all -Executable (Join-Path $packageRoot 'jre8emu-desktop.exe') }
    finally { Pop-Location }
}
Write-Output "PASS: extracted package contents, notices, static CRT and both-CPU CLI acceptance; $packageRoot"
