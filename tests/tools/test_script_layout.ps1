$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$scripts=Join-Path $repo 'scripts'
$flat=@(Get-ChildItem -LiteralPath $scripts -File | Where-Object {$_.Name -ne 'README.md'})
if($flat.Count){throw 'Executable scripts must live in a purpose folder'}
$mapping=@(Import-Csv (Join-Path $repo 'docs/tools/SCRIPT_LAYOUT_20261224.csv'))
$seen=@{}
foreach($row in $mapping){
    if($seen.ContainsKey($row.new)){throw "Duplicate moved-script destination: $($row.new)"}
    $seen[$row.new]=$true
    if(!(Test-Path -LiteralPath (Join-Path $repo $row.new) -PathType Leaf)){throw "Moved script is missing: $($row.new)"}
    if(Test-Path -LiteralPath (Join-Path $repo $row.old)){throw "Obsolete flat script remains: $($row.old)"}
}
$count=0
foreach($file in Get-ChildItem -LiteralPath $scripts -Recurse -File -Filter '*.ps1'){
    $tokens=$null;$errors=$null
    [Management.Automation.Language.Parser]::ParseFile($file.FullName,[ref]$tokens,[ref]$errors) | Out-Null
    if($errors.Count){throw "PowerShell parse failure: $($file.FullName): $($errors[0].Message)"}
    $text=[IO.File]::ReadAllText($file.FullName)
    foreach($match in [regex]::Matches($text,'Join-Path\s+\$PSScriptRoot\s+[''"]([^''"$*?]+)[''"]')){
        $target=[IO.Path]::GetFullPath((Join-Path $file.DirectoryName $match.Groups[1].Value))
        if(!(Test-Path -LiteralPath $target)){throw "Missing script-relative import/asset: $($file.Name): $($match.Groups[1].Value)"}
    }
    foreach($match in [regex]::Matches($text,'\$PSScriptRoot/(?<path>[A-Za-z0-9_./-]+\.(?:ps1|cmd|cs|sh))')){
        $target=[IO.Path]::GetFullPath((Join-Path $file.DirectoryName $match.Groups['path'].Value))
        if(!(Test-Path -LiteralPath $target)){throw "Missing direct script-relative entrypoint: $($file.Name): $($match.Groups['path'].Value)"}
    }
    $count++
}
# Check live launch/configuration callers against the recorded old names.
# Historical reports and the old-to-new inventory deliberately keep old paths.
$callers=@((Join-Path $repo 'makefile'))+@(Get-ChildItem (Join-Path $repo '.github/workflows'),(Join-Path $repo '.vscode') -Recurse -File | ForEach-Object FullName)
foreach($path in $callers){
    $text=[IO.File]::ReadAllText($path)
    foreach($row in $mapping){if($text.Contains($row.old) -or $text.Contains($row.old.Replace('/','\')) -or $text.Contains($row.old.Replace('/','\\'))){throw "Obsolete script path in active caller: $path -> $($row.old)"}}
}
Write-Output "PASS: script categories, moved entrypoints, $count PowerShell parsers/imports and active Make/CI/editor callers"
