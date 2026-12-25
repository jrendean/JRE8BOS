# Shared managed-app installation. Preserve card content and remove only aliases
# of the supplied COM after its canonical copy has been verified.
function Install-ManagedApp {
    param([Parameter(Mandatory=$true)][string]$Source,
          [Parameter(Mandatory=$true)][string]$CardRoot,
          [Parameter(Mandatory=$true)][ValidateSet('OS','UTILS','GAMES','DIAG')][string]$Folder)
    $name=[IO.Path]::GetFileName($Source)
    if($name -notmatch '^[A-Za-z0-9_]{1,8}\.COM$') { throw "Invalid managed COM name: $name" }
    if(!(Test-Path -LiteralPath $Source -PathType Leaf)) { throw "Missing app: $Source" }
    $card=[IO.Path]::GetFullPath($CardRoot).TrimEnd('\','/')
    $directory=Join-Path $card $Folder
    $destination=Join-Path $directory $name
    New-Item -ItemType Directory -Force $directory | Out-Null
    Copy-Item -LiteralPath $Source -Destination $destination -Force
    if((Get-FileHash -LiteralPath $Source).Hash -ne (Get-FileHash -LiteralPath $destination).Hash) { throw "Staged app differs: $destination" }
    foreach($alias in @('','OS','UTILS','GAMES','DIAG')) {
        if($alias -eq $Folder) { continue }
        $path=[IO.Path]::GetFullPath((Join-Path $(if($alias){Join-Path $card $alias}else{$card}) $name))
        if(!$path.StartsWith($card+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)) { throw 'Managed alias escaped the card folder.' }
        if(Test-Path -LiteralPath $path -PathType Leaf) { Remove-Item -LiteralPath $path -Force }
    }
    return $destination
}
