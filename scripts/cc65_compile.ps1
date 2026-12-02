# Compile through explicit per-output objects; keep failed/interrupted work contained.
function Invoke-Cc65Build {
    param([string]$Compiler,[string[]]$CompilerArguments,[string]$BaseDirectory=(Get-Location).Path)
    $resolve={param($p) if([IO.Path]::IsPathRooted($p)){[IO.Path]::GetFullPath($p)}else{[IO.Path]::GetFullPath((Join-Path $BaseDirectory $p))}}
    $output=$null
    for($i=0;$i -lt $CompilerArguments.Count-1;++$i){if($CompilerArguments[$i] -ceq '-o'){$output=&$resolve $CompilerArguments[$i+1]}}
    if(!$output){throw 'Contained cl65 builds require an explicit -o output path'}
    $objectRoot=Join-Path (Split-Path $output -Parent) (([IO.Path]::GetFileNameWithoutExtension($output))+'-objects')
    New-Item -ItemType Directory -Force -Path $objectRoot | Out-Null
    $common=@();$link=@();$units=@()
    $pathOptions=@('-I','-L','-C','-m','-l','-Ln','--include-dir','--asm-include-dir','--bin-include-dir','--config','--mapfile','--listing','--create-dep','--create-full-dep')
    $valueOptions=@('-D','-U','-t','--target','--cpu','-Wl','-Wa','-Wc','--code-name','--rodata-name','--data-name','--bss-name')
    for($i=0;$i -lt $CompilerArguments.Count;++$i){
        $a=$CompilerArguments[$i]
        if($a -ceq '-o'){$link+=@('-o',$output);++$i;continue}
        if($a -cin $valueOptions){
            ++$i;if($i -eq $CompilerArguments.Count){throw "Missing argument for $a"}
            $pair=@($a,$CompilerArguments[$i]);$link+=$pair;$common+=$pair;continue
        }
        if($a -cin $pathOptions){
            ++$i;if($i -eq $CompilerArguments.Count){throw "Missing argument for $a"}
            $p=&$resolve $CompilerArguments[$i];$link+=@($a,$p);$common+=@($a,$p);continue
        }
        if($a -cmatch '^(-I|-L|-C)(.+)$'){$a=$Matches[1]+(&$resolve $Matches[2])}
        $extension=[IO.Path]::GetExtension($a).ToLowerInvariant()
        if(!$a.StartsWith('-') -and $extension -in @('.c','.s','.asm')){
            $source=&$resolve $a
            $object=Join-Path $objectRoot ('{0:D2}-{1}.o' -f $units.Count,[IO.Path]::GetFileName($source))
            $units+=@{Source=$source;Object=$object};$link+=$object;continue
        }
        if(!$a.StartsWith('-') -and $extension -in @('.o','.obj','.lib','.a')){
            $p=&$resolve $a
            # Preserve library search names when they are resolved by -L.
            $link+=if(Test-Path -LiteralPath $p){$p}else{$a};continue
        }
        $link+=$a;$common+=$a
    }
    $preference=$ErrorActionPreference
    Push-Location -LiteralPath $objectRoot
    try {
        $ErrorActionPreference='Continue'
        foreach($unit in $units){
            # cl65 processes -o in order: it must precede the source with -c.
            & $Compiler @common -c -o $unit.Object $unit.Source 2>&1 | ForEach-Object {Write-Host $_}
            $status=$LASTEXITCODE
            if($status -ne 0){return $status}
        }
        if($common -ccontains '-c'){
            if($units.Count -ne 1){throw 'A single -c output requires one source'}
            Copy-Item -LiteralPath $units[0].Object -Destination $output
            return 0
        }
        & $Compiler @link 2>&1 | ForEach-Object {Write-Host $_}
        return $LASTEXITCODE
    } finally { $ErrorActionPreference=$preference; Pop-Location }
}
