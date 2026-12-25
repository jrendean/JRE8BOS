param(
    [Parameter(Mandatory=$true)][string]$Inventory,
    [Parameter(Mandatory=$true)][ValidateSet('MIT','Apache-2.0','GPL-3.0-or-later')][string]$License,
    [string]$Holder='JR Endean', [ValidateRange(1900,9999)][int]$Year=2026,
    [switch]$Apply
)
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
if($Holder -match '[^\x20-\x7E]'){throw 'Use a single-line ASCII copyright holder for byte-preserving headers'}
$utf8=New-Object Text.UTF8Encoding($false,$true)
$inventoryPath=if([IO.Path]::IsPathRooted($Inventory)){$Inventory}else{Join-Path $repo $Inventory}
$rows=Import-Csv -LiteralPath $inventoryPath
$derived=@('emulator/src/devices/audio.c','emulator/src/devices/fx.c',
    'emulator/src/devices/graphics.c','emulator/src/devices/scanout.c',
    'emulator/src/devices/vera.c','emulator/src/devices/video.c','src/drivers/driver_vera_text.c')
$plan=@(foreach($row in $rows | Where-Object {$_.ProposedAction -eq 'Proposed source header'}) {
    if($row.Class -ne 'Project candidate'){throw "Not a reviewed project candidate: $($row.Path)"}
    $path=[IO.Path]::GetFullPath((Join-Path $repo $row.Path))
    if(!$path.StartsWith($repo+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)){throw 'Header target escapes the repository'}
    if((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $row.SHA256){throw "Source changed since inventory: $($row.Path)"}
    $bytes=[IO.File]::ReadAllBytes($path)
    $bom=if($bytes.Length -ge 3 -and $bytes[0] -eq 239 -and $bytes[1] -eq 187 -and $bytes[2] -eq 191){3}else{0}
    $text=$utf8.GetString($bytes,$bom,$bytes.Length-$bom)
    $newline=[regex]::Match($text,'\r?\n').Value
    if(!$newline){$newline=[Environment]::NewLine}
    $start=0
    if($text.StartsWith('#!') -or $text -match '^(?i)@echo off(?:\r?\n|$)') {
        $first=[regex]::Match($text,'^[^\n]*(?:\n|$)');$start=$first.Length
    }
    # Python's coding cookie must stay on one of the first two lines.
    $rest=$text.Substring($start)
    if($row.Path.EndsWith('.py') -and $rest -match '^#[^\r\n]*coding[:=]') {
        $start+=[regex]::Match($rest,'^[^\n]*(?:\n|$)').Length
    }
    $expression=$License
    $credit="Copyright (c) $Year $Holder"
    if($row.Path -in $derived) {
        $credit+=' (project-authored portions)'
        if($License -ne 'MIT'){$expression+=" AND MIT"}
    }
    if($row.HeaderStyle -eq 'C comment'){$header="/* $credit$newline * SPDX-License-Identifier: $expression$newline */$newline$newline"}
    elseif($row.HeaderStyle -eq 'Assembly semicolon'){$header="; $credit$newline; SPDX-License-Identifier: $expression$newline$newline"}
    elseif($row.HeaderStyle -eq 'Hash comment'){$header="# $credit$newline# SPDX-License-Identifier: $expression$newline$newline"}
    elseif($row.HeaderStyle -eq 'REM after echo-off'){$header="REM $credit$newline`REM SPDX-License-Identifier: $expression$newline$newline"}
    else{throw "Unreviewed comment syntax: $($row.Path)"}
    if($text.Substring(0,[Math]::Min($text.Length,500)).Contains("Copyright (c) $Year $Holder")) {
        throw "Possible existing header; refresh/review rather than duplicate: $($row.Path)"
    }
    $offset=$bom+$utf8.GetByteCount($text.Substring(0,$start))
    $prefix=$utf8.GetBytes($header)
    $updated=New-Object byte[] ($bytes.Length+$prefix.Length)
    [Array]::Copy($bytes,0,$updated,0,$offset)
    [Array]::Copy($prefix,0,$updated,$offset,$prefix.Length)
    [Array]::Copy($bytes,$offset,$updated,$offset+$prefix.Length,$bytes.Length-$offset)
    # Existing body bytes are copied, never normalized/re-encoded. Validate all
    # candidates before the first mutation; missing/changed inputs fail closed.
    [pscustomobject]@{Path=$path;Relative=$row.Path;Before=$row.SHA256;Bytes=$updated}
})
Write-Output "Prepared $($plan.Count) headers for $License, $Holder, $Year. Third-party/pending/generated/data files excluded."
if(!$Apply){Write-Output 'Dry run only; no file was changed.';return}
foreach($entry in $plan) {
    if((Get-FileHash -LiteralPath $entry.Path).Hash -ne $entry.Before){throw "Concurrent source change: $($entry.Relative)"}
    [IO.File]::WriteAllBytes($entry.Path,$entry.Bytes)
}
Write-Output "Applied $($plan.Count) source headers; original body bytes, BOMs and line endings preserved."
