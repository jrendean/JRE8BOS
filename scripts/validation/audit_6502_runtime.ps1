param(
    [string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{''}),
    [string]$OutDir='output/experiments/runtime-audit',
    [string]$RomMap='output/rom/6502/rom.map',
    [switch]$VerifyRom
)
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$out=[IO.Path]::GetFullPath((Join-Path $repo $OutDir))
$outputRoot=[IO.Path]::GetFullPath((Join-Path $repo 'output'))+[IO.Path]::DirectorySeparatorChar
if(!$out.StartsWith($outputRoot,[StringComparison]::OrdinalIgnoreCase)){throw 'Runtime audit output must be under repository output/'}
$mapPath=Join-Path $repo $RomMap
if(!(Test-Path -LiteralPath $mapPath)){throw 'Build the ROM first: make rom_6502'}
$ar=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command ar65
$ca=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command ca65
$cl=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command cl65
$od=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command od65
$ccRoot=Split-Path (Split-Path $ca -Parent) -Parent
$archive=Join-Path $repo 'src/platform/6502/rom/runtime/sbc.lib'
$stock=Join-Path $ccRoot 'lib/supervision.lib'
foreach($dir in @($out,"$out/archive","$out/supervision","$out/rebuild")){
    New-Item -ItemType Directory -Force -Path $dir | Out-Null
}
$members=@(& $ar t $archive);if($LASTEXITCODE){throw 'Cannot list sbc.lib'}
$stockMembers=@(& $ar t $stock);if($LASTEXITCODE){throw 'Cannot list supervision.lib'}
if(Compare-Object $members $stockMembers){throw 'Archive member sets differ; review the installed cc65 baseline'}
# Extraction is confined to named output folders; never trust member paths.
foreach($name in $members){if($name -notmatch '^[A-Za-z0-9_.-]+\.o$'){throw "Unexpected archive member: $name"}}
foreach($item in @(@{Dir='archive';Lib=$archive},@{Dir='supervision';Lib=$stock})){
    Push-Location -LiteralPath "$out/$($item.Dir)"
    try {& $ar x $item.Lib @members;if($LASTEXITCODE){throw 'Archive extraction failed'}} finally {Pop-Location}
}
$map=[IO.File]::ReadAllText($mapPath)
$linked=@([regex]::Matches($map,'(?m)^[^\r\n]*sbc\.lib\(([^)]+)\):\r?$') | ForEach-Object {$_.Groups[1].Value})
if(!$linked.Count){throw 'Map contains no sbc.lib members'}
$rows=foreach($name in $members){
    $original=Join-Path "$out/archive" $name;$reference=Join-Path "$out/supervision" $name
    $hash=(Get-FileHash -LiteralPath $original).Hash;$stockHash=(Get-FileHash -LiteralPath $reference).Hash
    [pscustomobject]@{Member=$name;Linked=$name -in $linked;Bytes=(Get-Item -LiteralPath $original).Length;
        SHA256=$hash;StockSHA256=$stockHash;Identical=$hash -eq $stockHash}
}
$rows | Export-Csv "$out/members.csv" -NoTypeInformation
$rows | Where-Object Linked | Export-Csv "$out/linked.csv" -NoTypeInformation
$different=@($rows | Where-Object {!$_.Identical})
if($different.Count -ne 1 -or $different[0].Member -ne 'crt0.o'){throw 'More than the startup object differs; do not assume the stock base is equivalent'}
& $od --dump-options --dump-files "$out/archive/crt0.o" | Set-Content "$out/startup-origin.txt"
if($LASTEXITCODE){throw 'Cannot inspect archived startup'}
& $ca (Join-Path $repo 'src/platform/6502/rom/runtime/crt0.s') -I (Join-Path $ccRoot 'asminc') -o "$out/rebuild/crt0.o"
if($LASTEXITCODE){throw 'Startup assembly failed'}
Copy-Item -LiteralPath $stock -Destination "$out/rebuild/sbc.lib" -Force
& $ar r "$out/rebuild/sbc.lib" "$out/rebuild/crt0.o"
if($LASTEXITCODE){throw 'Archive reconstruction failed'}
Write-Host "PASS: $($members.Count-1)/$($members.Count) stock members identical; only crt0.o customized; $($linked.Count) members linked"
if($VerifyRom){
    # Preserve object/library ordering from the map. Moving run_program.s.o
    # ahead of the archive changes addresses even when instructions are equal.
    $firstLibrary=$map.IndexOf('sbc.lib(');$before=@();$after=@()
    $objectRoot=Join-Path (Split-Path $mapPath -Parent) 'rom_burn-objects'
    foreach($match in [regex]::Matches($map,'(?m)^(\d\d-[^:\r\n]+\.o):')){
        $path=Join-Path $objectRoot $match.Groups[1].Value
        if(!(Test-Path -LiteralPath $path)){throw "Retained ROM object missing: $path; rebuild make rom_6502"}
        if($match.Index -lt $firstLibrary){$before+=$path}else{$after+=$path}
    }
    if(!$before.Count -or !$after.Count){throw 'Unexpected ROM object/library layout'}
    $expected=(Get-FileHash -LiteralPath (Join-Path (Split-Path $mapPath -Parent) 'rom_burn.bin')).Hash
    foreach($variant in @('baseline','rebuilt')){
        $library=if($variant -eq 'baseline'){$archive}else{"$out/rebuild/sbc.lib"}
        & $cl --cpu 65C02 -t none @before $library @after -C (Join-Path $repo 'src/platform/6502/rom/rom.cfg') -m "$out/rebuild/$variant.map" -o "$out/rebuild/$variant.bin"
        if($LASTEXITCODE){throw "ROM relink failed: $variant"}
        if((Get-FileHash -LiteralPath "$out/rebuild/$variant.bin").Hash -ne $expected){throw "$variant relink differs from the existing ROM; no hardware artifacts changed"}
    }
    Write-Host "PASS: original and reconstructed archives produce identical ROM SHA256 $expected"
}
