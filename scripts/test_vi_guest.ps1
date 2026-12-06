param([string[]]$OnlyCase=@('normal','typing','writer-missing','ui-corrupt','catalog','extended','library-missing'),
      [ValidateSet('6502','z80')][string[]]$Machine=@('6502','z80'))
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot 'toolchain.ps1')
$repoRoot=Split-Path $PSScriptRoot -Parent
$testRoot=Join-Path $repoRoot 'output/tests/vi'
$library=Join-Path $repoRoot 'output/emulator/msvc/jre8emu_core.lib'
if(!(Test-Path -LiteralPath $library)) { throw 'VI guest checks need the existing emulator core library (make emulator)' }

Enter-HostCompilerEnvironment
$null=Build-HostGuestHarness -Destination "$testRoot/guest.exe" -Source tests/vi/guest.c
$runRoot=Join-Path $testRoot ([guid]::NewGuid().ToString('N'))
foreach($board in $Machine) {
    foreach($case in $OnlyCase) {
        $staged=Join-Path $runRoot "$board-$case"
        New-Item -ItemType Directory -Force -Path $staged | Out-Null
        Copy-Item -Path "$repoRoot/output/sd/$board/*" -Destination $staged -Recurse
        Copy-Item -LiteralPath "$repoRoot/output/$board/VI.COM","$repoRoot/output/$board/VI.OVL","$repoRoot/output/$board/ELIB.OVL","$repoRoot/output/$board/FWRITE.OVL" -Destination "$staged/OS" -Force
        [IO.File]::WriteAllText("$staged/EDIT.TXT","ONE`r`nTWO`r`n",[Text.Encoding]::ASCII)
        [IO.File]::WriteAllText("$staged/OVERMAX.TXT",('X'*32768),[Text.Encoding]::ASCII)
        [IO.File]::WriteAllBytes("$staged/BINARY.DAT",[byte[]](65,0,66))
        if($case -eq 'library-missing') { Remove-Item -LiteralPath "$staged/OS/ELIB.OVL" }
        if($case -eq 'writer-missing') { Remove-Item -LiteralPath "$staged/OS/FWRITE.OVL" }
        if($case -eq 'ui-corrupt') {
            $path="$staged/OS/VI.OVL"; $bytes=[IO.File]::ReadAllBytes($path); $bytes[$bytes.Length-1]=$bytes[$bytes.Length-1] -bxor 1
            [IO.File]::WriteAllBytes($path,$bytes)
        }
        $image=Join-Path $runRoot "$board-$case.img"
        & (Join-Path $PSScriptRoot 'create_sd_image.ps1') -Source $staged -Destination $image | Out-Null
        $nativePreference=$ErrorActionPreference
        try {
            $ErrorActionPreference='Continue'
            & "$testRoot/guest.exe" $board "$repoRoot/output/rom/$board/rom_burn.bin" $image $case 2>&1 | ForEach-Object {Write-Output "$_"}
        } finally {$ErrorActionPreference=$nativePreference}
        if($LASTEXITCODE -ne 0) { throw "VI guest failure: $board/$case" }
    }
}
