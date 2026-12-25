$ErrorActionPreference='Stop'
$repoRoot=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$testRoot=Join-Path $repoRoot ('output/tests/emulator-sd/'+[guid]::NewGuid().ToString('N'))
$source=Join-Path $testRoot 'sd/6502'
$image=Join-Path $testRoot 'emulator/images/6502/sdcard.img'
$updater=Join-Path $repoRoot 'scripts/build/update_emulator_sd.ps1'
New-Item -ItemType Directory -Force -Path $source | Out-Null
[IO.File]::WriteAllText((Join-Path $source 'STAGE0.BIN'),'stage',[Text.Encoding]::ASCII)
[IO.File]::WriteAllText((Join-Path $source 'SYSTEM.BIN'),'system',[Text.Encoding]::ASCII)
function Refresh { & $updater -Machine 6502 -OutputRoot $testRoot | Out-Null }
function ImageHash { return (Get-FileHash -LiteralPath $image).Hash }
function Assert([bool]$condition,[string]$message) { if(!$condition) { throw $message } }
Refresh
Assert ((Get-Item -LiteralPath $image).Length -eq 16777216) 'Initial image was not created'
$hash=ImageHash; $written=(Get-Item -LiteralPath $image).LastWriteTimeUtc
Refresh
Assert ((Get-Item -LiteralPath $image).LastWriteTimeUtc -eq $written) 'Unchanged image was rebuilt'
$stage=Join-Path $source 'SYSTEM.BIN'; $stageTime=(Get-Item -LiteralPath $stage).LastWriteTimeUtc
[IO.File]::WriteAllText($stage,'SYSTEM',[Text.Encoding]::ASCII)
[IO.File]::SetLastWriteTimeUtc($stage,$stageTime)
Refresh
Assert ((ImageHash) -ne $hash) 'Same-size/same-timestamp content change was missed'
$hash=ImageHash
[IO.File]::WriteAllText((Join-Path $source 'NEW.BAS'),"10 END`n",[Text.Encoding]::ASCII)
Refresh
Assert ((ImageHash) -ne $hash) 'Added file was missed'
$hash=ImageHash
Remove-Item -LiteralPath (Join-Path $source 'NEW.BAS')
Refresh
Assert ((ImageHash) -ne $hash) 'Removed file was missed'
$hash=ImageHash
$invalid=Join-Path $source 'NAME-TOO-LONG.BAS'
[IO.File]::WriteAllText($invalid,'bad',[Text.Encoding]::ASCII)
$failed=$false
try { Refresh } catch { $failed=$true }
Assert $failed 'Invalid staging did not fail'
Assert ((ImageHash) -eq $hash) 'Generation failure replaced the previous image'
Remove-Item -LiteralPath $invalid
$stream=[IO.File]::Open($image,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::Read)
try {
    [IO.File]::WriteAllText((Join-Path $source 'SYSTEM.BIN'),'new-system',[Text.Encoding]::ASCII)
    $failed=$false
    try { Refresh } catch { $failed=$true }
    Assert $failed 'Open image was silently replaced'
    Assert ((ImageHash) -eq $hash) 'Locked-image failure damaged the existing image'
} finally { $stream.Dispose() }
Refresh
Assert ((ImageHash) -ne $hash) 'Refresh did not recover after closing the image'
# Corruption of the output itself must also invalidate the cached source signature.
$expected=ImageHash
[IO.File]::WriteAllText($image,'corrupt',[Text.Encoding]::ASCII)
Refresh
Assert ((ImageHash) -eq $expected) 'Corrupt output image was not repaired'
Assert (@(Get-ChildItem -LiteralPath (Split-Path $image) -Filter '*.tmp*').Count -eq 0) 'Temporary files were left behind'
Write-Output 'PASS: SD image creation, unchanged skip, content edits, additions/removals, safe generation/lock failures, recovery and corrupt-image repair'
Write-Output "Artifacts: $testRoot"
