[CmdletBinding(SupportsShouldProcess=$true)]
param([string]$OutputRoot='output')
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$allowed=[IO.Path]::GetFullPath((Join-Path $repo 'output'))
$root=if([IO.Path]::IsPathRooted($OutputRoot)){[IO.Path]::GetFullPath($OutputRoot)}else{[IO.Path]::GetFullPath((Join-Path $repo $OutputRoot))}
$sep=[IO.Path]::DirectorySeparatorChar
if($root -ne $allowed -and !$root.StartsWith($allowed+$sep,[StringComparison]::OrdinalIgnoreCase)){
    throw 'Organization is confined to repository output/; source folders are not build output'
}
function Assert-LocalPath([string]$path){
    $full=[IO.Path]::GetFullPath($path)
    if($full -ne $root -and !$full.StartsWith($root+$sep,[StringComparison]::OrdinalIgnoreCase)){throw "Path escaped output root: $full"}
    # GetFullPath alone does not detect junctions/symlinks in parent paths.
    $current=$full
    while($current -and ($current -eq $allowed -or $current.StartsWith($allowed+$sep,[StringComparison]::OrdinalIgnoreCase))){
        if((Test-Path -LiteralPath $current) -and ((Get-Item -LiteralPath $current -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)){
            throw "Refusing to move through a junction or symlink: $current"
        }
        $current=[IO.Path]::GetDirectoryName($current)
    }
    return $full
}
$null=Assert-LocalPath $root
$keep=@('rom','sd','attiny','emulator','tests','temp','logs','experiments')+
    @(Get-ChildItem -LiteralPath (Join-Path $repo 'src/platform') -Directory | ForEach-Object {$_.Name})
$reserved=@{};$plan=New-Object 'System.Collections.Generic.List[object]'
if(Test-Path -LiteralPath $root){
    foreach($item in Get-ChildItem -LiteralPath $root -Force){
        if(($item.PSIsContainer -and $item.Name -in $keep) -or (!$item.PSIsContainer -and $item.Name -eq 'README.md')){continue}
        $category=if($item.PSIsContainer -and $item.Name -eq 'images'){'emulator'}elseif($item.PSIsContainer){'experiments'}elseif($item.Extension -in @('.log','.err','.out')){'logs'}else{'experiments/loose'}
        $destination=Join-Path (Join-Path $root $category) $item.Name
        $stem=if($item.PSIsContainer){$item.Name}else{[IO.Path]::GetFileNameWithoutExtension($item.Name)}
        $extension=if($item.PSIsContainer){''}else{$item.Extension}
        $suffix=0
        while((Test-Path -LiteralPath $destination) -or $reserved.ContainsKey($destination)){
            ++$suffix;$destination=Join-Path (Join-Path $root $category) ('{0}-{1:D3}{2}' -f $stem,$suffix,$extension)
        }
        $reserved[$destination]=$true
        $plan.Add([pscustomobject]@{Source=(Assert-LocalPath $item.FullName);Destination=(Assert-LocalPath $destination);
            Category=$category;Status='Pending'})
    }
}
$containers=@('logs','experiments','experiments/loose','emulator')
foreach($dir in $containers){$null=Assert-LocalPath (Join-Path $root $dir)}
if(!$plan.Count -and (Test-Path -LiteralPath (Join-Path $root 'README.md'))){
    Write-Host "Output is already organized: $root";return
}
if(!$PSCmdlet.ShouldProcess($root,"Group $($plan.Count) auxiliary paths; preserve deployment/build/test folders")){return}
foreach($dir in $containers){New-Item -ItemType Directory -Force -Path (Join-Path $root $dir) | Out-Null}
$journal=Join-Path $root ('logs/output-organization-'+[guid]::NewGuid().ToString('N')+'.csv')
try {
    foreach($move in $plan){
        # No merges, overwrites or deletes. Every source/destination was checked
        # before the first move; duplicate names receive a numbered suffix.
        Move-Item -LiteralPath $move.Source -Destination $move.Destination
        $move.Status='Moved'
    }
} finally {$plan | Export-Csv -LiteralPath $journal -NoTypeInformation}
$readme=Join-Path $root 'README.md'
if(!(Test-Path -LiteralPath $readme)){
    [IO.File]::WriteAllText($readme,@'
# Build output

Deployment: sd/ (card files), rom/ (ROM images), attiny/ (adapter firmware).
Builds: 6502/, z80/, emulator/. Managed emulator disks: emulator/images/.
Checks: tests/. Research and baselines: experiments/. Loose logs: logs/.
Compiler recovery/scratch: temp/. Historical loose probes: experiments/loose/.

See docs/BUILD_OUTPUT.md in the repository for commands and retention policy.
'@)
}
Write-Host "Organized $($plan.Count) paths. Move journal: $journal"
