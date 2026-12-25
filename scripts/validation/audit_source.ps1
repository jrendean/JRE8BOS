param([string]$OutDir='output/experiments/code-audit')
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$out=if([IO.Path]::IsPathRooted($OutDir)){$OutDir}else{Join-Path $repo $OutDir}
New-Item -ItemType Directory -Force $out | Out-Null
# This is an inventory/candidate finder, never an automatic review verdict.
# Tracked generated firmware remains visible; ignored build output is excluded.
$paths=@(& git -C $repo ls-files --cached --others --exclude-standard | Sort-Object -Unique)
if($LASTEXITCODE){throw 'Cannot enumerate repository source'}
if(!('Jre8AuditWindows' -as [type])) {
Add-Type -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.Text.RegularExpressions;
public static class Jre8AuditWindows {
    static Dictionary<string,List<string>> windows=new Dictionary<string,List<string>>();
    public static void Reset() { windows.Clear(); }
    public static void Add(string path,string[] lines) {
        var text=new List<string>();var positions=new List<int>();
        for(int i=0;i<lines.Length;i++) {
            string s=Regex.Replace(lines[i].Trim(),@"\s+"," ");
            if(s.Length==0 || s.StartsWith("//") || s.StartsWith("/*") || s.StartsWith("*") || s.StartsWith(";")) continue;
            text.Add(s);positions.Add(i+1);
        }
        for(int i=0;i+10<=text.Count;i++) {
            string key=String.Join("\n",text.GetRange(i,10).ToArray());
            if(key.Length<240) continue;
            List<string> entries;
            if(!windows.TryGetValue(key,out entries)) {entries=new List<string>();windows.Add(key,entries);}
            entries.Add(path+":"+positions[i]);
        }
    }
    public static string[][] Results() {
        var result=new List<string[]>();var seen=new HashSet<string>();
        foreach(var pair in windows) {
            var files=new SortedSet<string>();
            foreach(string entry in pair.Value) files.Add(entry.Substring(0,entry.LastIndexOf(':')));
            if(files.Count<2) {
                if(pair.Value.Count<2) continue;
                int first=Int32.Parse(pair.Value[0].Substring(pair.Value[0].LastIndexOf(':')+1));
                string lastEntry=pair.Value[pair.Value.Count-1];
                int last=Int32.Parse(lastEntry.Substring(lastEntry.LastIndexOf(':')+1));
                if(last-first<12) continue; // ignore overlapping windows in one file
            }
            string group=String.Join(";",new List<string>(files).ToArray());
            if(!seen.Add(group)) continue; // one representative per file set
            result.Add(new[]{String.Join(";",pair.Value.ToArray()),pair.Key});
        }
        return result.ToArray();
    }
}
'@
}
[Jre8AuditWindows]::Reset()
$inventory=foreach($path in $paths) {
    if($path -match '^docs/(?:audit/)?CODE_AUDIT_(INVENTORY|CLONES)\.csv$'){continue}
    $full=Join-Path $repo $path
    if(!(Test-Path -LiteralPath $full -PathType Leaf)){continue}
    $extension=[IO.Path]::GetExtension($path).ToLowerInvariant()
    $source=$extension -in @('.c','.h','.s','.asm','.inc','.ps1','.cmd','.sh','.pld','.bas','.cmake','.cfg') -or
        [IO.Path]::GetFileName($path) -in @('makefile','CMakeLists.txt')
    $area=if($path -match '^src/apps/os/basic/'){ 'BASIC' }
        elseif($path -match '^src/apps/os/vi/'){ 'VI' }
        elseif($path -match '^src/apps/games/'){ 'Games' }
        elseif($path -match '^src/apps/'){ 'Apps and SDK' }
        elseif($path -match '^src/firmware/Input/'){ 'ATtiny' }
        elseif($path -match '^src/firmware/'){ 'GAL and CPLD' }
        elseif($path -match '^src/platform/'){ 'CPU backends' }
        elseif($path -match '^src/drivers/'){ 'Drivers and FAT' }
        elseif($path -match '^src/'){ 'ROM stage OS' }
        elseif($path -match '^emulator/third_party/'){ 'Vendor references' }
        elseif($path -match '^emulator/'){ 'Emulator' }
        elseif($path -match '^scripts/'){ 'Build tooling' }
        elseif($path -match '^tests/'){ 'Tests' }
        elseif($path -match '^assets/'){ 'Assets' }else{'Project configuration/docs'}
    $kind=if($path -match '^emulator/third_party/'){ 'Vendor/reference' }
        elseif($path -match '^src/firmware/' -and !$source -and $extension -ne '.md'){ 'Generated/tool artifact' }
        elseif($source){ 'Maintained source' }else{'Document/data/configuration'}
    $lines=if($source){[IO.File]::ReadAllLines($full)}else{@()}
    if($source -and $kind -ne 'Vendor/reference'){[Jre8AuditWindows]::Add($path,$lines)}
    [pscustomobject]@{Path=$path;Area=$area;Kind=$kind;Lines=$lines.Count;
        Bytes=(Get-Item -LiteralPath $full).Length;SHA256=(Get-FileHash -LiteralPath $full).Hash;
        Review='Inventory only; manual disposition in CODE_AUDIT_FINDINGS.md'}
}
$inventory | Export-Csv (Join-Path $out 'inventory.csv') -NoTypeInformation
$clones=@([Jre8AuditWindows]::Results() | ForEach-Object {
    [pscustomobject]@{Locations=$_[0];Representative=$_[1];Status='Candidate; inspect semantics before sharing'}
})
$clones | Export-Csv (Join-Path $out 'clones.csv') -NoTypeInformation
$inventory | Group-Object Area | Sort-Object Name | ForEach-Object {
    '{0}: {1} files, {2} source lines' -f $_.Name,$_.Count,($_.Group | Measure-Object Lines -Sum).Sum
}
Write-Output "Clone candidates: $($clones.Count). Reports: $out"
