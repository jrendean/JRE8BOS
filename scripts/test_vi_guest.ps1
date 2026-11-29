param([string[]]$OnlyCase=@('normal','typing','writer-missing','ui-corrupt','catalog'),
      [ValidateSet('6502','z80')][string[]]$Machine=@('6502','z80'))
$ErrorActionPreference='Stop'
$repoRoot=Split-Path $PSScriptRoot -Parent
$testRoot=Join-Path $repoRoot 'output/tests/vi'
$library=Join-Path $repoRoot 'output/emulator/msvc/jre8emu_core.lib'
if(!(Test-Path -LiteralPath $library)) { throw 'VI guest checks need the existing emulator core library (make emulator)' }
$vswhere=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$vs=& $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
Import-Module (Join-Path $vs 'Common7/Tools/Microsoft.VisualStudio.DevShell.dll')
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
& cl /nologo /MD /O2 /W4 /WX /D_CRT_SECURE_NO_WARNINGS /Iemulator/include tests/vi/guest.c $library "/Fo$testRoot/" "/Fe$testRoot/guest.exe"
if($LASTEXITCODE -ne 0) { throw 'VI guest runner compilation failed' }
$runRoot=Join-Path $testRoot ([guid]::NewGuid().ToString('N'))
foreach($board in $Machine) {
    foreach($case in $OnlyCase) {
        $staged=Join-Path $runRoot "$board-$case"
        New-Item -ItemType Directory -Force -Path $staged | Out-Null
        Copy-Item -Path "$repoRoot/output/sd/$board/*" -Destination $staged -Recurse
        Copy-Item -LiteralPath "$repoRoot/output/$board/VI.COM","$repoRoot/output/$board/VI.OVL","$repoRoot/output/$board/FWRITE.OVL" -Destination "$staged/OS" -Force
        [IO.File]::WriteAllText("$staged/EDIT.TXT","ONE`r`nTWO`r`n",[Text.Encoding]::ASCII)
        [IO.File]::WriteAllText("$staged/OVERMAX.TXT",('X'*32768),[Text.Encoding]::ASCII)
        [IO.File]::WriteAllBytes("$staged/BINARY.DAT",[byte[]](65,0,66))
        if($case -eq 'writer-missing') { Remove-Item -LiteralPath "$staged/OS/FWRITE.OVL" }
        if($case -eq 'ui-corrupt') {
            $path="$staged/OS/VI.OVL"; $bytes=[IO.File]::ReadAllBytes($path); $bytes[$bytes.Length-1]=$bytes[$bytes.Length-1] -bxor 1
            [IO.File]::WriteAllBytes($path,$bytes)
        }
        $image=Join-Path $runRoot "$board-$case.img"
        & (Join-Path $PSScriptRoot 'create_sd_image.ps1') -Source $staged -Destination $image | Out-Null
        & "$testRoot/guest.exe" $board "$repoRoot/output/rom/$board/rom_burn.bin" $image $case
        if($LASTEXITCODE -ne 0) { throw "VI guest failure: $board/$case" }
    }
}
