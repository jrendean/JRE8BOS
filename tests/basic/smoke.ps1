param([string]$Executable,[switch]$Faults)
$ErrorActionPreference='Stop'
$repoRoot=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
if(!$Executable) { $Executable=Join-Path $repoRoot 'output/tests/basic/basic-guest.exe' }
$runRoot=Join-Path $repoRoot ('output/tests/basic/smoke/'+[guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force -Path $runRoot | Out-Null
foreach($board in @('6502','z80')) {
    $cases=if($Faults){@('normal','writer-missing','writer-corrupt','writer-wrongcpu','engine-missing','engine-corrupt','engine-truncated')}else{@('normal')}
    foreach($case in $cases) {
    $staged=Join-Path $runRoot "$board-$case"
    New-Item -ItemType Directory -Path $staged | Out-Null
    Copy-Item -Path (Join-Path $repoRoot "output/sd/$board/*") -Destination $staged -Recurse
    Copy-Item -LiteralPath (Join-Path $repoRoot "output/$board/BASIC.COM") -Destination (Join-Path $staged 'OS/BASIC.COM')
    Copy-Item -LiteralPath (Join-Path $repoRoot "output/$board/ECHO.COM") -Destination (Join-Path $staged 'OS/ECHO.COM')
    Copy-Item -LiteralPath (Join-Path $repoRoot "output/$board/BASIC.OVL"),(Join-Path $repoRoot "output/$board/FWRITE.OVL") -Destination (Join-Path $staged 'OS')
    if($case -ne 'normal') {
        $module=if($case.StartsWith('writer-')){'FWRITE.OVL'}else{'BASIC.OVL'}
        $modulePath=Join-Path $staged "OS/$module"
        if($case.EndsWith('-missing')) { Remove-Item -LiteralPath $modulePath }
        else {
            $bytes=[IO.File]::ReadAllBytes($modulePath)
            if($case.EndsWith('-corrupt')) { $bytes[$bytes.Length-1]=$bytes[$bytes.Length-1] -bxor 1 }
            elseif($case.EndsWith('-wrongcpu')) { $bytes[5]=if($board -eq '6502'){2}else{1} }
            elseif($case.EndsWith('-truncated')) { $bytes=[byte[]]$bytes[0..40] }
            [IO.File]::WriteAllBytes($modulePath,$bytes)
        }
    }
    Copy-Item -LiteralPath (Join-Path $repoRoot 'assets/basic/COUNT.BAS') -Destination $staged
    [IO.File]::WriteAllText((Join-Path $staged 'BAD.BAS'),"20 END`n10 PRINT 9`n",[Text.Encoding]::ASCII)
    $image=Join-Path $runRoot "$board-$case.img"
    & (Join-Path $repoRoot 'scripts/create_sd_image.ps1') -Source $staged -Destination $image | Out-Null
    $before=(Get-FileHash -LiteralPath $image).Hash
    & $Executable $board (Join-Path $repoRoot "output/rom/$board/rom_burn.bin") $image $case
    if($LASTEXITCODE -ne 0) { throw "BASIC guest smoke failed: $board; $runRoot" }
    if((Get-FileHash -LiteralPath $image).Hash -ne $before) { throw 'Base image was modified' }
    }
}
Write-Output "BASIC acceptance artifacts: $runRoot"
