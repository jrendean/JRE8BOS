param([ValidateSet('VI','EDIT')][string]$Editor='VI',[string[]]$OnlyCase=@(),
      [ValidateSet('6502','z80')][string[]]$Machine=@('6502','z80'),
      [string]$AppRoot='output',
      [ValidateSet(1,2,4)][int]$SectorsPerCluster=1,
      [ValidateRange(1000000,50000000)][int[]]$ClockHz=@(10000000))
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$repoRoot=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$nativeRoot=if([IO.Path]::IsPathRooted($AppRoot)){$AppRoot}else{Join-Path $repoRoot $AppRoot}
if(!$OnlyCase.Count){$OnlyCase=if($Editor -eq 'VI'){@('normal','typing','writer-missing','ui-corrupt','catalog','extended','library-missing','vi-keyboard')}else{@('edit-cwd-paths','edit-system-wheel','edit-normal','edit-save-failure','edit-mouse','edit-controls','edit-visual','edit-dialog-perf','edit-dialog-navigation','edit-dialog-missing','edit-dialog-corrupt')}}
$testRoot=Join-Path $repoRoot ('output/tests/'+$Editor.ToLower())
$library=Join-Path $repoRoot 'output/emulator/msvc/jre8emu_core.lib'
if(!(Test-Path -LiteralPath $library)) { throw 'Editor guest checks need the existing emulator core library (make emulator)' }

Enter-HostCompilerEnvironment
$runRoot=Join-Path $testRoot ([guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force -Path $runRoot | Out-Null
# Distinct runs may test separate CPUs concurrently. Never replace a running
# Windows executable or share its host object directory with another run.
$guest=Build-HostGuestHarness -Destination "$runRoot/guest.exe" -Source tests/editor/guest.c
foreach($board in $Machine) {
    foreach($case in $OnlyCase) {
        $staged=Join-Path $runRoot "$board-$case"
        New-Item -ItemType Directory -Force -Path $staged | Out-Null
        Copy-Item -Path "$repoRoot/output/sd/$board/*" -Destination $staged -Recurse
        Copy-Item -LiteralPath "$nativeRoot/$board/system.bin" -Destination "$staged/SYSTEM.BIN" -Force
        foreach($artifact in @('EDIT.COM','EDIT.OVL','VI.COM','VI.OVL','ELIB.OVL','FWRITE.OVL','FPICK.OVL','PCMGAIN.OVL','EDIALOG.OVL','EPROMPT.OVL')) {
            Copy-Item -LiteralPath "$nativeRoot/$board/$artifact" -Destination "$staged/OS" -Force
        }
        if($case -like 'picker*') {
            Copy-Item -LiteralPath "$nativeRoot/$board/MODPLAY.COM" -Destination "$staged/UTILS/MODPLAY.COM" -Force
            New-Item -ItemType Directory -Force -Path "$staged/PICKTEST" | Out-Null
            [IO.File]::WriteAllText("$staged/PICKTEST/A.TXT","CHOSEN`r`n",[Text.Encoding]::ASCII)
            Copy-Item -LiteralPath "$staged/MODS/PROBE.MOD" -Destination "$staged/PICKTEST/B.MOD" -Force
            for($i=0;$i -lt 17;$i++) {[IO.File]::WriteAllText(("$staged/PICKTEST/F{0:D2}.TXT" -f $i),"PAGE $i",[Text.Encoding]::ASCII)}
            New-Item -ItemType Directory -Force -Path "$staged/PICKTEST/EMPTY" | Out-Null
            if($case -eq 'picker-missing') {
                Remove-Item -LiteralPath "$staged/OS/FPICK.OVL"
                $gain="$staged/OS/PCMGAIN.OVL";$bytes=[IO.File]::ReadAllBytes($gain)
                $bytes[$bytes.Length-1]=$bytes[$bytes.Length-1] -bxor 1;[IO.File]::WriteAllBytes($gain,$bytes)
            }
        }
        if($case -in @('edit-dialog-perf','edit-dialog-baseline','edit-system-wheel')) {
            New-Item -ItemType Directory -Force -Path "$staged/DGPERF" | Out-Null
            for($i=0;$i -lt 24;$i++) {[IO.File]::WriteAllText(("$staged/DGPERF/F{0:D2}.TXT" -f $i),'FILE',[Text.Encoding]::ASCII)}
        }
        # Isolated boot fixture: never change a user's staged preference.
        if($case -eq 'edit-system-wheel') {
            [IO.File]::WriteAllText("$staged/OS/WHEEL.CFG","INVERT`r`n",[Text.Encoding]::ASCII)
        } else {
            Remove-Item -LiteralPath "$staged/OS/WHEEL.CFG" -ErrorAction SilentlyContinue
        }
        [IO.File]::WriteAllText("$staged/EDIT.TXT","ONE`r`nTWO`r`n",[Text.Encoding]::ASCII)
        if($case -eq 'edit-cwd-paths') {
            [IO.File]::WriteAllText("$staged/OS/EDIT.TXT","DECOY`n",[Text.Encoding]::ASCII)
            New-Item -ItemType Directory -Force "$staged/A/BCDEFGH/IJKLMNOP" | Out-Null
            [IO.File]::WriteAllText("$staged/A/BCDEFGH/IJKLMNOP/QRSTUVWX.TXT","BOUNDARY`n",[Text.Encoding]::ASCII)
        }
        [IO.File]::WriteAllText("$staged/LONG.TXT",((0..39 | ForEach-Object { 'LINE{0:D2} abcdefghijklmnop' -f $_ }) -join "`n"),[Text.Encoding]::ASCII)
        [IO.File]::WriteAllText("$staged/OVERMAX.TXT",('X'*32768),[Text.Encoding]::ASCII)
        [IO.File]::WriteAllBytes("$staged/BINARY.DAT",[byte[]](65,0,66))
        if($case -eq 'library-missing') { Remove-Item -LiteralPath "$staged/OS/ELIB.OVL" }
        if($case -eq 'edit-dialog-missing') {
            Remove-Item -LiteralPath "$staged/OS/EDIALOG.OVL","$staged/OS/EPROMPT.OVL"
        }
        if($case -eq 'edit-dialog-corrupt') {
            $path="$staged/OS/EDIALOG.OVL";$bytes=[IO.File]::ReadAllBytes($path)
            $bytes[$bytes.Length-1]=$bytes[$bytes.Length-1] -bxor 1;[IO.File]::WriteAllBytes($path,$bytes)
        }
        if($case -in @('writer-missing','edit-save-failure')) { Remove-Item -LiteralPath "$staged/OS/FWRITE.OVL" }
        if($case -eq 'ui-corrupt') {
            $path="$staged/OS/VI.OVL"; $bytes=[IO.File]::ReadAllBytes($path); $bytes[$bytes.Length-1]=$bytes[$bytes.Length-1] -bxor 1
            [IO.File]::WriteAllBytes($path,$bytes)
        }
        $image=Join-Path $runRoot "$board-$case.img"
        & (Join-Path $PSScriptRoot '../build/create_sd_image.ps1') -Source $staged -Destination $image -SectorsPerCluster $SectorsPerCluster | Out-Null
        foreach($clock in $ClockHz) {
            $nativePreference=$ErrorActionPreference
            try {
                $ErrorActionPreference='Continue'
                & $guest $board "$repoRoot/output/rom/$board/rom_burn.bin" $image $case $clock 2>&1 | ForEach-Object {Write-Output "$_"}
            } finally {$ErrorActionPreference=$nativePreference}
            if($LASTEXITCODE -ne 0) { throw "$Editor guest failure: $board/$case at $clock Hz" }
        }
    }
}
