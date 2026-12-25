param([Parameter(Mandatory=$true)][string]$FixtureRoot,[ValidateSet('rev4','r48.156.1','installed')][string]$VeraProfile='rev4')
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
. (Join-Path $repo 'scripts/utils/vera_compat_report.ps1')
function Check([bool]$Value,[string]$Message) { if(!$Value) { throw $Message } }
function Reject([scriptblock]$Action) {
    $caught=$false
    try { & $Action | Out-Null } catch { $caught=$true }
    Check $caught 'Expected report rejection.'
}
function Encode-SyntheticReport($Report) {
    $wire=New-Object 'Collections.Generic.List[byte]'
    $text="VERACOMP1 BEGIN`n"
    foreach($row in $Report.records) {
        $text+=$row.kind
        foreach($value in $row.values) { $wire.Add([byte]$value); $text+=(' {0:X2}' -f [int]$value) }
        $text+="`n"
    }
    $crc=[Jre8Bos.VeraFlash.Wire]::Crc($wire.ToArray(),$wire.Count)
    return $text+('VERACOMP1 END {0:X8}' -f $crc)+"`n"
}
function Encode-SyntheticReport($Report) {
    $wire=New-Object 'Collections.Generic.List[byte]'
    $text="VERACOMP1 BEGIN`n"
    foreach($row in $Report.records) {
        $text+=$row.kind
        foreach($value in $row.values) { $wire.Add([byte]$value); $text+=(' {0:X2}' -f [int]$value) }
        $text+="`n"
    }
    $crc=[Jre8Bos.VeraFlash.Wire]::Crc($wire.ToArray(),$wire.Count)
    return $text+('VERACOMP1 END {0:X8}' -f $crc)+"`n"
}
foreach($board in @('6502','z80')) {
    $path=Join-Path $FixtureRoot "$board/report-1.txt"
    $text=Get-Content -LiteralPath $path -Raw
    $a=ConvertFrom-VeraCompatReport $text
    $b=ConvertFrom-VeraCompatReport (Get-Content -LiteralPath (Join-Path $FixtureRoot "$board/report-2.txt") -Raw)
    Check ($a.restored -and $b.restored -and $a.increments -and $b.increments) 'Guest observer failed restoration or increment capture.'
    if($VeraProfile -eq 'rev4') {
        Check ($a.dcsel_mask -eq 2 -and !$a.version) 'Legacy emulator was relabeled as installed hardware.'
    } else {
        Check ($a.dcsel_mask -eq 126 -and $a.version -eq '48.156.1') 'R48 guest did not see the selected profile.'
        $fixture=if($VeraProfile -eq 'installed' -and $board -eq 'z80'){'emulator/tests/vera/installed-z80-48.156.1.txt'}else{'emulator/tests/vera/installed-48.156.1.txt'}
        $physical=ConvertFrom-VeraCompatReport (Get-Content -LiteralPath (Join-Path $repo $fixture) -Raw)
        Check (@(Compare-VeraCompatReport $physical $a).Count -eq 0) 'Actual guest observations differ from installed hardware.'
    }
    Check (@(Compare-VeraCompatReport $a $b).Count -eq 0) 'Repeated guest observations differ.'
    $a | ConvertTo-Json -Depth 10 | Set-Content -LiteralPath (Join-Path $FixtureRoot "$board/reference.json")
    Reject { ConvertFrom-VeraCompatReport ($text.Replace('VERACOMP1 END','VERACOMP1 MISSING')) }
    Reject { ConvertFrom-VeraCompatReport ($text.Replace('BANK 02','BANK 03')) }
    Reject { ConvertFrom-VeraCompatReport ($text.Replace('SPI 36 06','SPI 36 07')) }
    Reject { ConvertFrom-VeraCompatReport ($text+"`n"+$text) }
    # Alter one controlled observation after parsing; comparison must retain
    # the difference even though it ignores original cursor/address context.
    $changed=$a | ConvertTo-Json -Depth 10 | ConvertFrom-Json
    $changed.records[3].values[3]=($changed.records[3].values[3] -bxor 1)
    Check (@(Compare-VeraCompatReport $a $changed).Count -eq 1) 'Controlled difference was hidden.'
    $changed=$a | ConvertTo-Json -Depth 10 | ConvertFrom-Json
    $changed.records[3].values[2]=($changed.records[3].values[2] -bxor 128)
    Check (@(Compare-VeraCompatReport $a $changed).Count -eq 0) 'VGA field bit should be excluded.'
    $changed=$a | ConvertTo-Json -Depth 10 | ConvertFrom-Json
    $changed.increments=$false
    Check (@(Compare-VeraCompatReport $a $changed).Count -eq 1) 'Changed increment-skip state was hidden.'
    # This synthetic report checks decoding only; it does not implement or
    # claim to predict the installed module's complete banked behavior.
    $changed=$a | ConvertTo-Json -Depth 10 | ConvertFrom-Json
    $changed.records[66].values=@(63,126,86,48,156,1)
    $decoded=ConvertFrom-VeraCompatReport (Encode-SyntheticReport $changed)
    Check ($decoded.version -eq '48.156.1' -and $decoded.dcsel_mask -eq 126) 'Extended version/DCSEL decoding failed.'
    $changed.records[157].values[0]=($changed.records[157].values[0] -bxor 1)
    $decoded=ConvertFrom-VeraCompatReport (Encode-SyntheticReport $changed)
    Check (!$decoded.restored) 'Incomplete restoration was hidden.'
    $changed=$a | ConvertTo-Json -Depth 10 | ConvertFrom-Json
    $changed.increments=$false
    Check (@(Compare-VeraCompatReport $a $changed).Count -eq 1) 'Changed increment-skip state was hidden.'
    # This synthetic report checks decoding only; it does not implement or
    # claim to predict the installed module's complete banked behavior.
    $changed=$a | ConvertTo-Json -Depth 10 | ConvertFrom-Json
    $changed.records[66].values=@(63,126,86,48,156,1)
    $decoded=ConvertFrom-VeraCompatReport (Encode-SyntheticReport $changed)
    Check ($decoded.version -eq '48.156.1' -and $decoded.dcsel_mask -eq 126) 'Extended version/DCSEL decoding failed.'
    $changed.records[157].values[0]=($changed.records[157].values[0] -bxor 1)
    $decoded=ConvertFrom-VeraCompatReport (Encode-SyntheticReport $changed)
    Check (!$decoded.restored) 'Incomplete restoration was hidden.'
    Write-Output "PASS: $board actual report CRC, strict schema, cached repeat, restoration and controlled comparison"
}
$capture=Join-Path $repo 'scripts/utils/capture_vera_compat.ps1'
$guard=Join-Path $FixtureRoot 'existing.json'
[IO.File]::WriteAllText($guard,'preserve')
Reject { & $capture -Port VERA_NO_SUCH_PORT -OutFile $guard }
Check ([IO.File]::ReadAllText($guard) -eq 'preserve') 'Existing report overwritten.'
Write-Output 'PASS: capture refuses existing output before opening a serial port'
