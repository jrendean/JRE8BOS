[CmdletBinding()]
param([string]$Executable='output/emulator/msvc/jre8emu.exe')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$Executable=(Resolve-Path -LiteralPath $Executable).Path
$runRoot=Join-Path $repoRoot ('output/tests/emulator-state/'+[guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $runRoot -Force | Out-Null
function InvokeEmulator([string[]]$Arguments,[int]$Expected=0) {
    # Windows PowerShell wraps native stderr as error records, including for
    # the deliberately rejected arguments below. Check the exit code ourselves.
    $ErrorActionPreference='Continue'
    $result=& $Executable @Arguments 2>&1
    $code=$LASTEXITCODE
    $ErrorActionPreference='Stop'
    if($code -ne $Expected) { throw "Expected exit $Expected; got ${code}: $result" }
    $result | Out-File -LiteralPath (Join-Path $runRoot 'commands.log') -Append
}
foreach($board in @('6502','z80')) {
    $rom=Join-Path $runRoot "$board.rom"
    $first=Join-Path $runRoot "$board-first.state"
    $expected=Join-Path $runRoot "$board-expected.state"
    $actual=Join-Path $runRoot "$board-actual.state"
    $overlay=Join-Path $runRoot "$board.ovl"
    $image=Join-Path $runRoot "$board.img"
    $bytes=New-Object byte[] 32768
    if($board -eq '6502') {
        [byte[]]$code=0xa9,0x37,0x8d,0,2,0xee,1,2,0x4c,0,0x80
        $bytes[0x7ffd]=0x80
    } else { [byte[]]$code=0x3e,0x37,0x32,0,0x82,0x21,1,0x82,0x34,0xc3,0,0 }
    [Array]::Copy($code,$bytes,$code.Length)
    [IO.File]::WriteAllBytes($rom,$bytes)
    [IO.File]::WriteAllBytes($image,(New-Object byte[] 4096))
    $common=@('--machine',$board,'--rom',$rom,'--cpu-hz','10000000','--sd-image',$image)
    $romHash=(Get-FileHash -LiteralPath $rom).Hash
    $imageHash=(Get-FileHash -LiteralPath $image).Hash
    InvokeEmulator ($common+@('--cycles','748','--snapshot-out',$expected))
    InvokeEmulator ($common+@('--cycles','17','--snapshot-out',$first,'--sd-overlay-out',$overlay))
    InvokeEmulator ($common+@('--cycles','731','--snapshot-in',$first,'--snapshot-out',$actual))
    if((Get-FileHash -LiteralPath $expected).Hash -ne (Get-FileHash -LiteralPath $actual).Hash) {
        throw "Snapshot continuation differs: $board"
    }
    InvokeEmulator ($common+@('--cycles','17','--sd-overlay-in',$overlay,'--snapshot-out',$actual))
    if((Get-FileHash -LiteralPath $first).Hash -ne (Get-FileHash -LiteralPath $actual).Hash) {
        throw "Overlay reopen differs: $board"
    }
    InvokeEmulator ($common+@('--cycles','1','--snapshot-out',$rom)) 2
    InvokeEmulator ($common+@('--cycles','1','--sd-overlay-out',$image)) 2
    $script=Join-Path $runRoot "$board.debug"
    [IO.File]::WriteAllText($script,"run 17`nregs`npeek memory 0 2`nstep 2`n")
    InvokeEmulator ($common+@('--debug-script',$script))
    $manifest=Join-Path $runRoot "$board.run"
    InvokeEmulator ($common+@('--cycles','731','--snapshot-in',$first,'--digest-out',$manifest))
    $fields=@{}
    foreach($line in Get-Content -LiteralPath $manifest) {
        $pair=$line -split '=',2; if($pair.Length -eq 2) { $fields[$pair[0]]=$pair[1] }
    }
    if($fields['format'] -ne 'J8RUN1' -or $fields['rom_sha256'] -ne $romHash -or $fields['audio_frames'] -ne '3') {
        throw "Invalid run manifest: $board"
    }
    $manifestHash=(Get-FileHash -LiteralPath $manifest).Hash
    InvokeEmulator ($common+@('--cycles','1','--digest-out',$manifest)) 1
    if((Get-FileHash -LiteralPath $manifest).Hash -ne $manifestHash) { throw 'Existing manifest replaced.' }
    if((Get-FileHash -LiteralPath $rom).Hash -ne $romHash -or (Get-FileHash -LiteralPath $image).Hash -ne $imageHash) {
        throw "Input modified: $board"
    }
    Write-Output "PASS: $board CLI snapshot continuation, overlay reopen, debugger and input-file protection"
}
Write-Output "State smoke artifacts: $runRoot"
# Expected negative cases deliberately return nonzero. Publish this script's
# own successful result so Actions' pwsh wrapper does not reuse that exit code.
exit 0
