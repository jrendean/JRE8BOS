[CmdletBinding()]
param([ValidateSet('6502','z80','all')][string]$Machine='all',[string]$Executable,[string]$AdapterFirmware)
$ErrorActionPreference='Stop'
$repoRoot=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
if(!$Executable) { $Executable=Join-Path $repoRoot 'output/emulator/msvc/jre8emu-desktop.exe' }
$Executable=(Resolve-Path -LiteralPath $Executable).Path
$runRoot=Join-Path $repoRoot ('output/emulator/desktop-smoke/'+[guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $runRoot -Force | Out-Null
$boards=if($Machine -eq 'all'){@('6502','z80')}else{@($Machine)}
$configuration=Join-Path $runRoot 'settings.ini'
$ini=''; $hashes=@{}
foreach($board in $boards) {
    $image=Join-Path $runRoot "$board.img"
    & (Join-Path $repoRoot 'scripts/build/create_sd_image.ps1') -Source (Join-Path $repoRoot "output/sd/$board") -Destination $image | Out-Null
    $before=(Get-FileHash -LiteralPath $image).Hash
    $hashes[$board]=$before
    $rom=Join-Path $repoRoot "output/rom/$board/rom_burn.bin"
    $ini+="[$board]`r`nROM=$rom`r`nSDImage=$image`r`n"
    if($AdapterFirmware) { $firmware=(Resolve-Path -LiteralPath $AdapterFirmware).Path; $ini+="AdapterFirmware=$firmware`r`n" }
}
[IO.File]::WriteAllText($configuration,$ini,[Text.Encoding]::ASCII)
foreach($board in $boards) {
    $image=Join-Path $runRoot "$board.img"
    $rom=Join-Path $repoRoot "output/rom/$board/rom_burn.bin"
    $report=Join-Path $runRoot "$board.txt"
    # Quote explicit paths because Start-Process joins ArgumentList into a Windows command line.
    $arguments=@('--machine',$board,'--settings',('"'+$configuration+'"'),'--smoke-test',('"'+$report+'"'))
    if($Machine -eq 'all') { $arguments+='--smoke-switch' }
    $process=Start-Process -FilePath $Executable -ArgumentList $arguments -WindowStyle Hidden -PassThru
    # Clocked FPGA pipelines add host work. Keep the guest cycle/report gates,
    # but allow loaded or slower hosts enough wall time to finish them.
    if(!$process.WaitForExit(180000)) {
        # Only stop the process created by this test, never a user's emulator session.
        $process.Kill(); throw "Desktop test timed out for $board; artifacts: $runRoot"
    }
    if($process.ExitCode -ne 0 -or !(Test-Path -LiteralPath $report)) { throw "Desktop test failed for $board; artifacts: $runRoot" }
    $result=Get-Content -LiteralPath $report -First 1
    if($result -notlike 'PASS:*') { throw $result }
    if((Get-FileHash -LiteralPath $image).Hash -ne $hashes[$board]) { throw 'Desktop modified the read-only base image.' }
    Write-Output "${board}: $result"
}
Write-Output "Desktop smoke artifacts: $runRoot"
