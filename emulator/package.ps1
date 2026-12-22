[CmdletBinding()]
param([string]$BuildDir='output/emulator/package-build',
      [string]$OutDir='output/emulator/packages',[switch]$GuestSmoke)
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot -Parent
$buildPath=if([IO.Path]::IsPathRooted($BuildDir)){$BuildDir}else{Join-Path $repoRoot $BuildDir}
$outPath=if([IO.Path]::IsPathRooted($OutDir)){$OutDir}else{Join-Path $repoRoot $OutDir}
& (Join-Path $PSScriptRoot 'build.ps1') -Test -StaticRuntime -OutDir $buildPath
$cmake=(Get-Command cmake.exe -ErrorAction Stop).Source
$cpack=Join-Path (Split-Path $cmake -Parent) 'cpack.exe'
New-Item -ItemType Directory -Path $outPath -Force | Out-Null
& $cpack --config (Join-Path $buildPath 'CPackConfig.cmake') -C Release -B $outPath
if($LASTEXITCODE -ne 0) { throw 'Emulator packaging failed.' }
# Read the configured filename rather than selecting an older ZIP in OutDir.
$config=Get-Content -LiteralPath (Join-Path $buildPath 'CPackConfig.cmake')
$name=[regex]::Match(($config -join "`n"),'set\(CPACK_PACKAGE_FILE_NAME "([^"]+)"\)').Groups[1].Value
if(!$name) { throw 'Missing CPack archive filename.' }
$archive=Join-Path $outPath ($name+'.zip')
& (Join-Path $PSScriptRoot 'tests/test_package.ps1') -Archive $archive -GuestSmoke:$GuestSmoke
Write-Output "Validated emulator package: $archive"
