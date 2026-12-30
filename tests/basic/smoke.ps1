param([string]$Executable,[string]$BasicRoot,[string]$SystemRoot,[string]$NativeRoot,[Alias('Case')][string[]]$OnlyCase,[switch]$Faults,[switch]$FlowOnly,[switch]$IoOnly,[switch]$ArraysOnly,[switch]$StringsOnly,[switch]$FunctionsOnly,[switch]$ConversionsOnly,[switch]$Full,[switch]$Benchmark,[ValidateSet('6502','z80')][string[]]$Machine=@('6502','z80'))
$ErrorActionPreference='Stop'
$nativeExplicit=$PSBoundParameters.ContainsKey('NativeRoot')
$repoRoot=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
if(!$BasicRoot) { $BasicRoot=Join-Path $repoRoot 'output' }
if(!$SystemRoot) { $SystemRoot=Join-Path $repoRoot 'output' }
if(!$NativeRoot) { $NativeRoot=$BasicRoot }
if(!$Executable) { $Executable=Join-Path $repoRoot 'output/tests/basic/basic-guest.exe' }
$runRoot=Join-Path $repoRoot ('output/tests/basic/smoke/'+[guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force -Path $runRoot | Out-Null
foreach($board in $Machine) {
    $cases=if($OnlyCase){$OnlyCase}elseif($Benchmark){@('benchmark')}elseif($ArraysOnly){@('arrays')}elseif($StringsOnly){@('strings')}elseif($ConversionsOnly){@('conversions')}elseif($FunctionsOnly){@('conversions','functions','str-missing','str-corrupt','str-wrongcpu','str-truncated','str-oldversion')}elseif($IoOnly){@('io','string-data','string-input','io-missing','io-corrupt','io-wrongcpu','io-truncated','io-oldversion')}elseif($FlowOnly){@('flow')}elseif($Faults){@('normal','writer-missing','writer-corrupt','writer-wrongcpu','writer-oldversion','num-missing','num-corrupt','num-wrongcpu','num-truncated','num-oldversion','engine-missing','engine-corrupt','engine-truncated','engine-oldversion')}elseif($Full){@('normal')}else{@('smoke')}
    # The default boot harness also exercises SYSTEM's command-line editor.
    if($cases -eq 'smoke' -and !$OnlyCase) { $cases+=@('shell-no-tab','shell-complete') }
    foreach($case in $cases) {
    $staged=Join-Path $runRoot "$board-$case"
    New-Item -ItemType Directory -Path $staged | Out-Null
    Copy-Item -Path (Join-Path $repoRoot "output/sd/$board/*") -Destination $staged -Recurse
    Copy-Item -LiteralPath (Join-Path $BasicRoot "$board/BASIC.COM") -Destination (Join-Path $staged 'OS/BASIC.COM')
    Copy-Item -LiteralPath (Join-Path $SystemRoot "$board/system.bin") -Destination (Join-Path $staged 'SYSTEM.BIN')
    Copy-Item -LiteralPath (Join-Path $repoRoot "output/$board/ECHO.COM") -Destination (Join-Path $staged 'OS/ECHO.COM')
    if($case -eq 'shell-complete' -or $case -eq 'shell-no-tab') {
        $helper=Join-Path $staged 'OS/TAB.COM'
        if($case -eq 'shell-complete') {
            Copy-Item (Join-Path $NativeRoot "$board/TAB.COM") $helper -Force
            foreach($file in 'BERRY.TXT','BERRY2.TXT','BALL.TXT','ZED.TXT'){
                [IO.File]::WriteAllText((Join-Path $staged "GAMES/$file"),$file)
            }
        } elseif(Test-Path -LiteralPath $helper){Remove-Item -LiteralPath $helper}
        # This namesake would echo the draft if Tab were resolved through CWD.
        Copy-Item (Join-Path $repoRoot "output/$board/ECHO.COM") (Join-Path $staged 'TAB.COM')
    }
    if($case -eq 'bench-wide') {
        Copy-Item -LiteralPath (Join-Path $NativeRoot "$board/BENCH.COM") -Destination (Join-Path $staged 'DIAG/BENCH.COM')
        [IO.File]::WriteAllBytes((Join-Path $staged 'BENCH.BIN'),(New-Object byte[] 40000))
    }
    if($case -eq 'audit-frontends') {
        foreach($utility in @('DIR','ATTRIB','ECHO','REN','MKDIR','RMDIR','TOUCH','DATE','TYPE')) {
            Copy-Item -LiteralPath (Join-Path $NativeRoot "$board/$utility.COM") -Destination (Join-Path $staged "OS/$utility.COM")
        }
        Copy-Item -LiteralPath (Join-Path $NativeRoot "$board/DEBUG.COM") -Destination (Join-Path $staged 'UTILS/DEBUG.COM')
    }
    if($case -eq 'audit-bank-load') {
        Copy-Item -LiteralPath (Join-Path $NativeRoot "$board/BANK.COM") -Destination (Join-Path $staged 'UTILS/BANK.COM')
        $exact=New-Object byte[] 16384
        for($i=0;$i -lt $exact.Length;++$i){$exact[$i]=0xA5}
        [IO.File]::WriteAllBytes((Join-Path $staged 'EXACT.BIN'),$exact)
    }
    if($case -eq 'audit-bank-raw') { Copy-Item -LiteralPath (Join-Path $NativeRoot "$board/BANK.COM") -Destination (Join-Path $staged 'UTILS/BANK.COM') }
    if($case -eq 'audit-utilities' -or $case -eq 'fat-mutation') {
        $utilities=if($case -eq 'fat-mutation'){@('COPY','MOVE','DEL','REN','RMDIR')}else{@('COPY','MOVE','DIR','LABEL','DEL')}
        foreach($utility in $utilities) {
            Copy-Item -LiteralPath (Join-Path $NativeRoot "$board/$utility.COM") -Destination (Join-Path $staged "OS/$utility.COM")
        }
    }
    Copy-Item -LiteralPath (Join-Path $repoRoot "output/tests/basic/$board-bank.COM") -Destination (Join-Path $staged 'OS/BNKTEST.COM')
    Copy-Item -LiteralPath (Join-Path $BasicRoot "$board/BASIC.OVL"),(Join-Path $BasicRoot "$board/BASICIO.OVL"),(Join-Path $BasicRoot "$board/BASICSTR.OVL"),(Join-Path $BasicRoot "$board/BASICMEM.OVL"),(Join-Path $BasicRoot "$board/BASICCTL.OVL"),(Join-Path $BasicRoot "$board/BASICDEV.OVL"),(Join-Path $BasicRoot "$board/BASICEXT.OVL"),(Join-Path $BasicRoot "$board/BASICRTC.OVL"),(Join-Path $BasicRoot "$board/BASICNUM.OVL"),(Join-Path $BasicRoot "$board/FWRITE.OVL") -Destination (Join-Path $staged 'OS')
    $fileModule=Join-Path $BasicRoot "$board/BASICFIL.OVL"
    if(Test-Path -LiteralPath $fileModule) { Copy-Item -LiteralPath $fileModule -Destination (Join-Path $staged 'OS') }
    if($case -eq 'c-text' -or $case -eq 'c-game' -or $case -eq 'c-effects' -or $case.StartsWith('brickrun') -or $case -eq 'modplay') {
        $native=if($case -eq 'c-text'){'TEXTDEMO.COM'}elseif($case -eq 'c-effects'){'SFXDEMO.COM'}elseif($case.StartsWith('brickrun')){'BRICKRUN.COM'}elseif($case -eq 'modplay'){'MODPLAY.COM'}else{'GAME.COM'}
        $nativePath=Join-Path $NativeRoot "$board/$native"
        if(!(Test-Path -LiteralPath $nativePath)) { if($nativeExplicit){throw "Missing requested native fixture: $nativePath"}; $nativePath=Join-Path $repoRoot "output/$board/$native" }
        $shipping=if($case -eq 'modplay'){'UTILS'}else{'GAMES'}
        Copy-Item -LiteralPath $nativePath -Destination (Join-Path $staged $shipping)
    }
    if($case -eq 'sieve') {
        $nativePath=Join-Path $NativeRoot "$board/SIEVE.COM"
        Copy-Item -LiteralPath $nativePath -Destination (Join-Path $staged 'UTILS')
        $env:JRE8BOS_SIEVE_MAP=[IO.Path]::ChangeExtension($nativePath,'.map')
    }
    if($case.StartsWith('brickrun') -or $case -eq 'gamecfg') {
        foreach($name in @('GAMES/BRICKRUN.CFG','GAMES/J8GAME.CFG','GAMES/SFXDEMO.CFG')) { $testConfig=Join-Path $staged $name;if(Test-Path -LiteralPath $testConfig){Remove-Item -LiteralPath $testConfig} }
    }
    if($case -eq 'gamecfg') {
        Copy-Item -LiteralPath (Join-Path $NativeRoot "$board/GAMECFG.OVL") -Destination (Join-Path $staged 'OS')
        Copy-Item -LiteralPath (Join-Path $NativeRoot "$board/SFXDEMO.COM") -Destination (Join-Path $staged 'GAMES')
        Copy-Item -Path (Join-Path $NativeRoot 'generated/settings/*.GSC') -Destination (Join-Path $staged 'GAMES')
        # A real legacy save must remain readable before the first v2 update.
        $legacy=[byte[]](74,56,71,83,1,12,1,2,5,5,1,0)
        for($i=0;$i -lt 11;$i++){$legacy[11]=$legacy[11] -bxor $legacy[$i]}
        [IO.File]::WriteAllBytes((Join-Path $staged 'GAMES/BRICKRUN.CFG'),$legacy)
        Copy-Item -LiteralPath (Join-Path $NativeRoot "$board/GAMECFG.COM") -Destination (Join-Path $staged 'UTILS/GAMECFG.COM')
        Copy-Item -LiteralPath (Join-Path $NativeRoot "$board/BRICKRUN.COM") -Destination (Join-Path $staged 'GAMES/BRICKRUN.COM')
        $env:JRE8BOS_BRICKRUN_MAP=Join-Path $NativeRoot "$board/BRICKRUN.map"
    }
    if($case -eq 'modplay') {
        foreach($module in @('FPICK.OVL','PCMGAIN.OVL')) {
            Copy-Item -LiteralPath (Join-Path (Split-Path $nativePath -Parent) $module) -Destination (Join-Path $staged 'OS')
        }
        & (Join-Path $repoRoot 'tests/mod/create_fixtures.ps1') -Destination (Join-Path $staged 'MODS')
        if(!$env:JRE8BOS_MOD_PROFILE -and !$env:JRE8BOS_MOD_CONTROLS_ONLY) {
            $local=Join-Path $repoRoot 'tests/fixtures/mod/local'
            foreach($file in Get-ChildItem -LiteralPath $local -Filter '*.MOD' -File) {
                $alias=$file.Name.Replace('!','')
                Copy-Item -LiteralPath $file.FullName -Destination (Join-Path $staged "MODS/$alias")
            }
            $missing=@('KRULL.MOD','MACGYVER.MOD','RED.MOD','RIGITAL.MOD','ROCKYTOP.MOD','T2.MOD','BLADERAV.MOD') | Where-Object {!(Test-Path -LiteralPath (Join-Path $staged "MODS/$_"))}
            $env:JRE8BOS_MOD_EXTRA_CORPUS=if(!$missing){'1'}else{$null}
            $env:JRE8BOS_MOD_CORPUS=if((Test-Path (Join-Path $staged 'MODS/1979AA.MOD')) -and (Test-Path (Join-Path $staged 'MODS/STARWAR.MOD'))){'1'}else{'0'}
            # Private diagnostic excerpt, never rewrite or publish the supplied song.
            # Start at orders 22..24 to reach the late failing passage quickly;
            # preserve stored pattern/sample offsets and the unused order entries.
            $takme=Join-Path $local 'TAKME.MOD'
            if(Test-Path -LiteralPath $takme) {
                $excerpt=[IO.File]::ReadAllBytes($takme);$excerpt[950]=3
                for($order=0;$order -lt 3;$order++) {$excerpt[952+$order]=$excerpt[952+22+$order]}
                [IO.File]::WriteAllBytes((Join-Path $staged 'MODS/TAKHOT.MOD'),$excerpt)
            }
            $env:JRE8BOS_MOD_LARGE=if((Test-Path (Join-Path $staged 'MODS/AIRWOLF.MOD')) -and (Test-Path (Join-Path $staged 'MODS/TAKME.MOD'))){'1'}else{''}
        }
        # Keep symbol lookups pinned to this run's copied app, even if another
        # build later replaces the native output map during a long playback.
        $mapFolder=New-Item -ItemType Directory -Path (Join-Path $runRoot "$board-$case-symbols")
        Copy-Item -LiteralPath (Join-Path (Split-Path $nativePath -Parent) 'MODPLAY.map') -Destination $mapFolder.FullName
    }
    if($case.StartsWith('writer-') -or $case.StartsWith('num-') -or $case.StartsWith('engine-') -or $case.StartsWith('io-') -or $case.StartsWith('ext-') -or $case.StartsWith('str-') -or $case.StartsWith('mem-') -or $case.StartsWith('dev-') -or $case.StartsWith('ctl-') -or $case.StartsWith('fil-')) {
        $module=if($case.StartsWith('writer-')){'FWRITE.OVL'}elseif($case.StartsWith('num-')){'BASICNUM.OVL'}elseif($case.StartsWith('io-')){'BASICIO.OVL'}elseif($case.StartsWith('ext-')){'BASICEXT.OVL'}elseif($case.StartsWith('str-')){'BASICSTR.OVL'}elseif($case.StartsWith('mem-')){'BASICMEM.OVL'}elseif($case.StartsWith('dev-')){'BASICDEV.OVL'}elseif($case.StartsWith('ctl-')){'BASICCTL.OVL'}elseif($case.StartsWith('fil-')){'BASICFIL.OVL'}else{'BASIC.OVL'}
        $modulePath=Join-Path $staged "OS/$module"
        if($case.EndsWith('-missing')) { Remove-Item -LiteralPath $modulePath }
        else {
            $bytes=[IO.File]::ReadAllBytes($modulePath)
            if($case.EndsWith('-corrupt')) { $bytes[$bytes.Length-1]=$bytes[$bytes.Length-1] -bxor 1 }
            elseif($case.EndsWith('-wrongcpu')) { $bytes[5]=if($board -eq '6502'){2}else{1} }
            elseif($case.EndsWith('-truncated')) { $bytes=[byte[]]$bytes[0..40] }
            elseif($case.EndsWith('-oldversion')) {
                $bytes[4]=if($module -eq 'FWRITE.OVL'){11}else{28}
                # Keep the CRC valid: this must fail the version gate alone.
                $crc=0xFFFF
                $table=@(0x0000,0x1021,0x2042,0x3063,0x4084,0x50A5,0x60C6,0x70E7,0x8108,0x9129,0xA14A,0xB16B,0xC18C,0xD1AD,0xE1CE,0xF1EF)
                for($i=0;$i -lt $bytes.Length;$i++) {
                    if($i -eq 18 -or $i -eq 19){continue}
                    $crc=$crc -bxor ([int]$bytes[$i] -shl 8)
                    $crc=(($crc -shl 4) -bxor $table[$crc -shr 12]) -band 0xFFFF
                    $crc=(($crc -shl 4) -bxor $table[$crc -shr 12]) -band 0xFFFF
                }
                $bytes[18]=$crc -band 255; $bytes[19]=$crc -shr 8
            }
            [IO.File]::WriteAllBytes($modulePath,$bytes)
        }
    }
    & (Join-Path $repoRoot 'scripts/build/stage_basic.ps1') -CardRoot $staged
    if($case -eq 'gw-output') {
        [IO.File]::WriteAllBytes((Join-Path $staged 'MAXFILE.DAT'),(New-Object byte[] 8161))
    }
    if($case -eq 'files') {
        New-Item -ItemType Directory -Force -Path (Join-Path $staged 'FSDIR/EMPTY') | Out-Null
        [IO.File]::WriteAllText((Join-Path $staged 'FSDIR/ONE.TXT'),"fixture`n",[Text.Encoding]::ASCII)
    }
    if($case -eq 'channels') {
        [IO.File]::WriteAllText((Join-Path $staged 'MIXED.TXT'),"one`r`ntwo`rthree`n`nlast",[Text.Encoding]::ASCII)
        [IO.File]::WriteAllText((Join-Path $staged 'LONGOK.TXT'),('x'*255)+"`r`n",[Text.Encoding]::ASCII)
        [IO.File]::WriteAllText((Join-Path $staged 'LONGBAD.TXT'),('y'*256)+"`n",[Text.Encoding]::ASCII)
        [IO.File]::WriteAllBytes((Join-Path $staged 'EMPTY.TXT'),[byte[]]@())
    }
    if($case -eq 'sprites') {
        $sprite=[byte[]](0..128 | ForEach-Object { $_ -bxor 0x5A })
        [IO.File]::WriteAllBytes((Join-Path $staged 'TEST.SPR'),[byte[]]$sprite[0..127])
        [IO.File]::WriteAllBytes((Join-Path $staged 'SHORT.SPR'),[byte[]]$sprite[0..126])
        [IO.File]::WriteAllBytes((Join-Path $staged 'LONG.SPR'),$sprite)
    }
    $flowPrefix="10 A=0:FOR I=1 TO 2:GOSUB 30000:NEXT I`n20 PRINT A:END`n"
    $flowPadding=''; $flowLine=100
    while($flowPadding.Length -lt 16400) { $flowPadding+="$flowLine REM "+('X'*58)+"`n"; $flowLine+=10 }
    [IO.File]::WriteAllText((Join-Path $staged 'FLOWBANK.BAS'),$flowPrefix+$flowPadding+"30000 FOR J=1 TO 2:A=A+I:NEXT J:RETURN`n",[Text.Encoding]::ASCII)
    [IO.File]::WriteAllText((Join-Path $staged 'FLOWZERO.BAS'),"10 FOR I=2 TO 1`n"+$flowPadding+"30000 NEXT I:PRINT 88:END`n",[Text.Encoding]::ASCII)
    [IO.File]::WriteAllText((Join-Path $staged 'BAD.BAS'),"20 END`n10 PRINT 9`n",[Text.Encoding]::ASCII)
    $large=''; $lineNumber=10
    while($large.Length -lt 20000) {
        $large+="$lineNumber REM "+('X'*58)+"`n"; $lineNumber+=10
    }
    $large+="10000 PRINT `"BANKED PROGRAM OK`"`n10010 END`n"
    [IO.File]::WriteAllText((Join-Path $staged 'LARGE.BAS'),$large,[Text.Encoding]::ASCII)
    [IO.File]::WriteAllText((Join-Path $staged 'LATEBAD.BAS'),$large+"1 END`n",[Text.Encoding]::ASCII)
    [IO.File]::WriteAllText((Join-Path $staged 'TOOBIG.BAS'),('X'*32768),[Text.Encoding]::ASCII)
    $maximum=''; $number=1
    while($maximum.Length -lt 32767) {
        $width=[Math]::Min(64,32767-$maximum.Length)
        $record=if($width -eq 63){"$number PRINT 321"}else{"$number REM"}
        $maximum+=$record.PadRight($width-1)+"`n"; ++$number
    }
    [IO.File]::WriteAllText((Join-Path $staged 'MAX.BAS'),$maximum,[Text.Encoding]::ASCII)
    [IO.File]::WriteAllText((Join-Path $staged 'OVERMAX.BAS'),$maximum+"32767 END`n",[Text.Encoding]::ASCII)
    [IO.File]::WriteAllText((Join-Path $staged 'IOBANK.BAS'),"10 READ A,B:PRINT A;B:RESTORE 30000:READ C:PRINT C:END`n"+$flowPadding+"30000 DATA -32768,32767`n",[Text.Encoding]::ASCII)
    $stringDataPrefix=@'
10 READ A$,N,B$:IF A$<>"banked" THEN 90
20 IF N<>7 THEN 90
30 IF B$<>"tail" THEN 90
40 RESTORE 30000:READ C$:IF C$<>A$ THEN 90
50 PRINT "PASS: BANKED STRING DATA":END
90 PRINT "FAIL: BANKED STRING DATA":END
'@
    [IO.File]::WriteAllText((Join-Path $staged 'STRBANK.BAS'),$stringDataPrefix+"`n"+$flowPadding+"30000 DATA `"banked`",7,`"tail`"`n",[Text.Encoding]::ASCII)
    $image=Join-Path $runRoot "$board-$case.img"
    & (Join-Path $repoRoot 'scripts/build/create_sd_image.ps1') -Source $staged -Destination $image | Out-Null
    $before=(Get-FileHash -LiteralPath $image).Hash
    $clockLabel=if($case -eq 'sieve' -and $env:JRE8BOS_SIEVE_HZ){"$env:JRE8BOS_SIEVE_HZ Hz"}else{'10 MHz'}
    Write-Host "RUN: $board BASIC $case (unthrottled, simulated $clockLabel)"
    $caseTimer=[Diagnostics.Stopwatch]::StartNew()
    if($case.StartsWith('brickrun')){$env:JRE8BOS_BRICKRUN_MAP=Join-Path (Split-Path $nativePath -Parent) 'BRICKRUN.map'}
    $nativePreference=$ErrorActionPreference
    try {
        # Preserve the whole native failure/serial trace before checking its exit.
        $ErrorActionPreference='Continue'
        $program=$Executable
        if($case -eq 'modplay') {
            # The guest opens only the fixed filename in this isolated snapshot.
            $program=(Resolve-Path -LiteralPath $Executable).Path
            Push-Location -LiteralPath $mapFolder.FullName -ErrorAction Stop
        }
        try {
            & $program $board (Join-Path $repoRoot "output/rom/$board/rom_burn.bin") $image $case
            $caseExit=$LASTEXITCODE
        } finally {
            if($case -eq 'modplay') { Pop-Location }
        }
    } finally { $ErrorActionPreference=$nativePreference }
    $caseTimer.Stop()
    if($case -eq 'modplay') {
        $capture=Join-Path $mapFolder.FullName "modplay-$board.bmp"
        if(Test-Path -LiteralPath $capture) {
            Copy-Item -LiteralPath $capture -Destination (Join-Path $repoRoot 'output/tests/basic')
        }
    }
    Write-Host ("TIMING {0} {1}: {2:N2} seconds" -f $board,$case,$caseTimer.Elapsed.TotalSeconds)
    if($caseExit -ne 0) { throw "BASIC guest smoke failed: $board; $runRoot" }
    if((Get-FileHash -LiteralPath $image).Hash -ne $before) { throw 'Base image was modified' }
    }
}
Write-Output "BASIC acceptance artifacts: $runRoot"
