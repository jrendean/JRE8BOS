[CmdletBinding()]
param([Parameter(Mandatory=$true)][ValidateSet('6502','z80')][string]$Machine,
      [Parameter(Mandatory=$true)][string]$Rom,
      [Parameter(Mandatory=$true)][string]$SdImage,
      [switch]$Turbo)
$ErrorActionPreference='Stop'
# Resolve user paths before changing directory; settings/image-builder paths
# then resolve inside this extracted package, independently of the checkout.
$romPath=(Resolve-Path -LiteralPath $Rom).Path
$imagePath=(Resolve-Path -LiteralPath $SdImage).Path
$arguments=@('--machine',$Machine,'--rom',$romPath,'--sd-image',$imagePath,
    '--settings',(Join-Path $PSScriptRoot 'emulator/settings.local.ini'))
if($Turbo) { $arguments+='--turbo' }
Push-Location -LiteralPath $PSScriptRoot
try { & (Join-Path $PSScriptRoot 'jre8emu-desktop.exe') @arguments }
finally { Pop-Location }
