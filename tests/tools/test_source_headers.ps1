$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$work=Join-Path $repo ('output/tests/source-headers/'+[guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force "$work/scripts/utils" | Out-Null
Copy-Item -LiteralPath "$repo/scripts/utils/apply_source_headers.ps1" -Destination "$work/scripts/utils/apply_source_headers.ps1"
$utf8=New-Object Text.UTF8Encoding($false)
function Check($condition,$message){if(!$condition){throw $message}}
$fixtures=@(
    @{path='a.c';style='C comment';body="int sample=1;`n";offset=0;header="/* Copyright (c) 2026 Test Owner`n * SPDX-License-Identifier: MIT`n */`n`n"},
    @{path='b.asm';style='Assembly semicolon';body="label: ret`r`n";offset=0;header="; Copyright (c) 2026 Test Owner`r`n; SPDX-License-Identifier: MIT`r`n`r`n"},
    @{path='c.sh';style='Hash comment';body="#!/bin/sh`necho sample`n";offset=10;header="# Copyright (c) 2026 Test Owner`n# SPDX-License-Identifier: MIT`n`n"},
    @{path='d.cmd';style='REM after echo-off';body="@echo off`r`necho sample`r`n";offset=11;header="REM Copyright (c) 2026 Test Owner`r`nREM SPDX-License-Identifier: MIT`r`n`r`n"},
    @{path='e.py';style='Hash comment';body="#!/usr/bin/python3`n# coding: utf-8`nprint('sample')`n";offset=35;header="# Copyright (c) 2026 Test Owner`n# SPDX-License-Identifier: MIT`n`n"},
    @{path='f.ps1';style='Hash comment';body="param()`r`nWrite-Output 'sample'`r`n";offset=0;header="# Copyright (c) 2026 Test Owner`r`n# SPDX-License-Identifier: MIT`r`n`r`n";bom=$true},
    @{path='src/drivers/driver_vera_text.c';style='C comment';body="/* Upstream attribution stays here. */`nint sample=2;`n";offset=0;header="/* Copyright (c) 2026 Test Owner (project-authored portions)`n * SPDX-License-Identifier: MIT`n */`n`n"}
)
foreach($fixture in $fixtures){
    $bytes=$utf8.GetBytes($fixture.body)
    if($fixture.bom){$bytes=[byte[]](@(239,187,191)+$bytes)}
    $target=Join-Path $work $fixture.path
    New-Item -ItemType Directory -Force (Split-Path $target -Parent) | Out-Null
    [IO.File]::WriteAllBytes($target,$bytes)
    $fixture.original=$bytes
}
[IO.File]::WriteAllBytes("$work/vendor.bin",[byte[]](1,2,3))
$inventory="$work/inventory.csv"
function Inventory {
    $rows=@(foreach($fixture in $fixtures){[pscustomobject]@{Path=$fixture.path;Class='Project candidate';ProposedAction='Proposed source header';HeaderStyle=$fixture.style;SHA256=(Get-FileHash (Join-Path $work $fixture.path)).Hash}})
    $rows+=[pscustomobject]@{Path='vendor.bin';Class='Existing third-party record';ProposedAction='Preserve existing bytes/notices';HeaderStyle='';SHA256=(Get-FileHash "$work/vendor.bin").Hash}
    $rows | Export-Csv $inventory -NoTypeInformation
}
function Run-Headers([switch]$Apply,[string]$License='MIT'){& "$work/scripts/utils/apply_source_headers.ps1" -Inventory $inventory -License $License -Holder 'Test Owner' -Apply:$Apply}
Inventory
$before=@($fixtures | ForEach-Object {(Get-FileHash (Join-Path $work $_.path)).Hash})
Run-Headers | Out-Null
$after=@($fixtures | ForEach-Object {(Get-FileHash (Join-Path $work $_.path)).Hash})
Check (!(Compare-Object $before $after)) 'Dry run changed source bytes'
# A late stale input must be detected before an earlier valid input is changed.
[IO.File]::AppendAllText("$work/f.ps1",'# concurrent edit')
$rejected=$false
try{Run-Headers -Apply | Out-Null}catch{$rejected=$true}
Check $rejected 'Stale inventory accepted'
Check ((Get-FileHash "$work/a.c").Hash -eq $before[0]) 'Preflight failure partially changed an earlier source'
[IO.File]::WriteAllBytes("$work/f.ps1",$fixtures[5].original)
Run-Headers -Apply | Out-Null
foreach($fixture in $fixtures){
    $expected=$fixture.body.Insert($fixture.offset,$fixture.header)
    $expectedBytes=$utf8.GetBytes($expected)
    if($fixture.bom){$expectedBytes=[byte[]](@(239,187,191)+$expectedBytes)}
    Check ([BitConverter]::ToString([IO.File]::ReadAllBytes((Join-Path $work $fixture.path))) -eq [BitConverter]::ToString($expectedBytes)) "Body/BOM/newline/shebang changed: $($fixture.path)"
}
Check ([BitConverter]::ToString([IO.File]::ReadAllBytes("$work/vendor.bin")) -eq '01-02-03') 'Vendor data changed'
Inventory
$rejected=$false
try{Run-Headers -Apply | Out-Null}catch{$rejected=$true}
Check $rejected 'Duplicate header accepted'
$tokens=$null;$errors=$null
$null=[Management.Automation.Language.Parser]::ParseFile("$work/f.ps1",[ref]$tokens,[ref]$errors)
Check (!$errors.Count) 'Header broke PowerShell syntax'
foreach($license in @('Apache-2.0','GPL-3.0-or-later')) {
    foreach($fixture in $fixtures){[IO.File]::WriteAllBytes((Join-Path $work $fixture.path),$fixture.original)}
    Inventory
    Run-Headers -Apply -License $license | Out-Null
    $ordinary=[IO.File]::ReadAllText("$work/a.c")
    $derived=[IO.File]::ReadAllText("$work/src/drivers/driver_vera_text.c")
    Check ($ordinary.Contains("SPDX-License-Identifier: $license")) "Wrong ordinary expression for $license"
    Check ($derived.Contains("SPDX-License-Identifier: $license AND MIT") -and $derived.Contains('Upstream attribution stays here.')) "Lost upstream MIT terms/credit for $license"
}
Write-Output 'PASS: source-header dry run, stale-input preflight, protected bytes, comment syntax and duplicate refusal'
