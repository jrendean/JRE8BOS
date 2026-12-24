[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$Source,
    [Parameter(Mandatory=$true)][string]$Destination,
    [string]$Stage0,
    [string]$System,
    [ValidateSet(1,2,4)][int]$SectorsPerCluster=1
)
# Deterministic 16 MiB FAT16 superfloppy. Guest traverses the real on-disk FAT.
$ErrorActionPreference='Stop'
$sourceRoot=(Resolve-Path -LiteralPath $Source).Path
$destinationPath=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Destination)
$rootSector=257
$dataSector=289
$clusterLimit=[int][Math]::Floor((32768-$dataSector)/$SectorsPerCluster)
$image=New-Object byte[] (32768*512)
function Put16([int]$at,[int]$value) {
    $image[$at]=[byte]($value -band 255); $image[$at+1]=[byte](($value -shr 8) -band 255)
}
function Put32([int]$at,[long]$value) {
    for($b=0;$b -lt 4;$b++) { $image[$at+$b]=[byte](($value -shr (8*$b)) -band 255) }
}
function ShortName([string]$name) {
    $upper=$name.ToUpperInvariant()
    if($upper -eq '.' -or $upper -eq '..') { return $upper.PadRight(11) }
    $parts=$upper.Split('.')
    if($parts.Count -gt 2 -or $parts[0] -notmatch '^[A-Z0-9_~-]{1,8}$' -or
        ($parts.Count -eq 2 -and $parts[1] -notmatch '^[A-Z0-9_~-]{1,3}$')) {
        throw "Staged filename is not supported FAT 8.3: $name"
    }
    $extension=if($parts.Count -eq 2){$parts[1]}else{''}
    return $parts[0].PadRight(8)+$extension.PadRight(3)
}
function ReadNode([IO.FileSystemInfo]$entry) {
    $node=[pscustomobject]@{Name=$entry.Name; Short=(ShortName $entry.Name); Path=$entry.FullName;
        Directory=$entry.PSIsContainer; Children=@(); Size=0; Cluster=0; Clusters=0; Parent=$null}
    if($node.Directory) {
        $node.Children=@(Get-ChildItem -LiteralPath $entry.FullName | Sort-Object Name | ForEach-Object { ReadNode $_ })
        $names=@{}
        foreach($child in $node.Children) {
            if($names.ContainsKey($child.Short)) { throw "Duplicate FAT name: $($child.Path)" }
            $names[$child.Short]=$true; $child.Parent=$node
        }
        $node.Size=($node.Children.Count+2)*32
    } else { $node.Size=$entry.Length }
    return $node
}
$root=[pscustomobject]@{Children=@(Get-ChildItem -LiteralPath $sourceRoot | Sort-Object Name | ForEach-Object { ReadNode $_ }); Cluster=0}
foreach($override in @(@('STAGE0.BIN',$Stage0),@('SYSTEM.BIN',$System))) {
    if($override[1]) {
        $entry=Get-Item -LiteralPath $override[1]
        if($entry.PSIsContainer) { throw "Expected a stage file: $($entry.FullName)" }
        $node=[pscustomobject]@{Name=$override[0]; Short=(ShortName $override[0]); Path=$entry.FullName;
            Directory=$false; Children=@(); Size=$entry.Length; Cluster=0; Clusters=0; Parent=$null}
        $root.Children=@($root.Children | Where-Object { $_.Short -ne $node.Short })+@($node)
    }
}
$root.Children=@($root.Children | Sort-Object Name)
if($root.Children.Count -gt 511) { throw 'Root directory exceeds 511 entries plus volume label.' }
$nodes=New-Object 'System.Collections.Generic.List[object]'
function Collect($node) {
    $nodes.Add($node)
    foreach($child in $node.Children) { Collect $child }
}
$rootNames=@{}
foreach($child in $root.Children) {
    if($rootNames.ContainsKey($child.Short)) { throw "Duplicate FAT root name: $($child.Name)" }
    $rootNames[$child.Short]=$true; $child.Parent=$root; Collect $child
}
$nextCluster=2
foreach($node in $nodes) {
    if($node.Size -gt $clusterLimit*512*$SectorsPerCluster) { throw "Staged file/directory is too large: $($node.Path)" }
    $node.Clusters=[int][Math]::Ceiling($node.Size/(512.0*$SectorsPerCluster))
    if($node.Clusters) { $node.Cluster=$nextCluster; $nextCluster+=$node.Clusters }
}
if($nextCluster-2 -gt $clusterLimit) { throw 'Staged tree exceeds the 16 MiB image.' }
$image[0]=0xeb; $image[1]=0x3c; $image[2]=0x90
[Array]::Copy([Text.Encoding]::ASCII.GetBytes('JRE8EMU '),0,$image,3,8)
Put16 11 512; $image[13]=$SectorsPerCluster; Put16 14 1; $image[16]=2; Put16 17 512
Put16 19 32768; $image[21]=0xf8; Put16 22 128; Put16 24 32; Put16 26 64
$image[36]=0x80; $image[38]=0x29; Put32 39 0x4a524538
[Array]::Copy([Text.Encoding]::ASCII.GetBytes('JRE8BOS EMU'),0,$image,43,11)
[Array]::Copy([Text.Encoding]::ASCII.GetBytes('FAT16   '),0,$image,54,8)
$image[510]=0x55; $image[511]=0xaa
Put16 512 0xfff8; Put16 514 0xffff
foreach($node in $nodes) {
    for($i=0;$i -lt $node.Clusters;$i++) {
        $next=if($i+1 -eq $node.Clusters){0xffff}else{$node.Cluster+$i+1}
        Put16 (512+2*($node.Cluster+$i)) $next
    }
}
[Array]::Copy($image,512,$image,129*512,128*512)
function WriteEntry([int]$at,[string]$short,[int]$attributes,[int]$cluster,[long]$length) {
    [Array]::Copy([Text.Encoding]::ASCII.GetBytes($short),0,$image,$at,11)
    $image[$at+11]=[byte]$attributes
    Put16 ($at+16) 33; Put16 ($at+18) 33; Put16 ($at+24) 33
    Put16 ($at+26) $cluster; Put32 ($at+28) $length
}
function WriteChildren($parent,[int]$at) {
    foreach($child in $parent.Children) {
        $attributes=if($child.Directory){0x10}else{0x20}
        $length=if($child.Directory){0}else{$child.Size}
        WriteEntry $at $child.Short $attributes $child.Cluster $length
        $at+=32
    }
}
WriteEntry ($rootSector*512) 'JRE8BOS EMU' 8 0 0
WriteChildren $root ($rootSector*512+32)
foreach($node in $nodes) {
    if(!$node.Clusters) { continue }
    $at=($dataSector+($node.Cluster-2)*$SectorsPerCluster)*512
    if($node.Directory) {
        WriteEntry $at (ShortName '.') 0x10 $node.Cluster 0
        WriteEntry ($at+32) (ShortName '..') 0x10 $node.Parent.Cluster 0
        WriteChildren $node ($at+64)
    } else {
        $bytes=[IO.File]::ReadAllBytes($node.Path)
        if($bytes.Length -ne $node.Size) { throw "Staged file changed while creating image: $($node.Path)" }
        [Array]::Copy($bytes,0,$image,$at,$bytes.Length)
    }
}
[IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($destinationPath)) | Out-Null
$stream=[IO.File]::Open($destinationPath,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
try { $stream.Write($image,0,$image.Length) } finally { $stream.Dispose() }
Write-Output "Created FAT16 image: $destinationPath ($($nodes.Count) entries, $($nextCluster-2) clusters)"
Get-FileHash -LiteralPath $destinationPath -Algorithm SHA256 | Format-List
