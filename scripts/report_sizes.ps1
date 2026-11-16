param(
    [ValidateSet("6502", "z80", "all")]
    [string]$Platform = "all",
    [string]$OutDir = "output",
    [string]$SysLoad6502 = "0x1000",
    [string]$ResidentLoad6502 = "0x8100",
    [string]$SysLoadZ80 = "0xE700",
    [string]$SysOrgZ80 = "33792",
    [string]$AppComs = ""
)

$ErrorActionPreference = "Stop"

function Convert-Number($value) {
    if ($value -match '^0x') {
        return [Convert]::ToInt32($value.Substring(2), 16)
    }
    if ($value -match '^\$') {
        return [Convert]::ToInt32($value.Substring(1), 16)
    }
    return [Convert]::ToInt32($value, 10)
}

function File-Length($path) {
    if (Test-Path -LiteralPath $path) {
        return (Get-Item -LiteralPath $path).Length
    }
    return $null
}

function Report-File($label, $path) {
    $length = File-Length $path
    if ($null -eq $length) {
        Write-Host ("  {0,-12} missing" -f $label)
        return
    }
    Write-Host ("  {0,-12} {1,6} bytes" -f $label, $length)
}

function Report-ComFiles($dir) {
    if (-not (Test-Path -LiteralPath $dir)) {
        return
    }
    $expected = @($AppComs -split '\s+' | Where-Object { $_ })
    if ($expected.Count -gt 0) {
        foreach ($name in $expected) {
            $path = Join-Path $dir $name
            Report-File $name $path
        }
    } else {
        $files = Get-ChildItem -LiteralPath $dir -Filter "*.COM" -File | Sort-Object Name
        foreach ($file in $files) {
            Write-Host ("  {0,-12} {1,6} bytes" -f $file.Name, $file.Length)
        }
    }
}

function Report-6502-App-Reserve($dir) {
    if (-not (Test-Path -LiteralPath $dir)) { return }
    $rows = @()
    foreach ($file in Get-ChildItem -LiteralPath $dir -Filter '*.COM' -File) {
        $mapPath = Join-Path $dir ($file.BaseName + '.map')
        if (-not (Test-Path -LiteralPath $mapPath)) { continue }
        $imageEnd = 0
        foreach ($line in Get-Content -LiteralPath $mapPath) {
            if ($line -match '^(STARTUP|CODE|RODATA|DATA|BSS)\s+[0-9A-Fa-f]{6}\s+([0-9A-Fa-f]{6})\s+') {
                $imageEnd = [Math]::Max($imageEnd, [Convert]::ToInt32($matches[2], 16))
            }
        }
        if ($imageEnd -ne 0) {
            $rows += [PSCustomObject]@{ Name = $file.Name; Reserve = 0x7F00 - $imageEnd - 1 }
        }
    }
    Write-Host '  tightest app reserves (image + BSS to $7F00; minimum 512):'
    foreach ($row in $rows | Sort-Object Reserve, Name | Select-Object -First 5) {
        Write-Host ('    {0,-12} {1,6} bytes ({2} above minimum)' -f $row.Name, $row.Reserve, ($row.Reserve - 512))
    }
}

function Report-6502 {
    $dir = Join-Path $OutDir "6502"
    $romDir = Join-Path (Join-Path $OutDir "rom") "6502"
    $sysLoad = Convert-Number $SysLoad6502
    $residentLoad = Convert-Number $ResidentLoad6502
    $sysLength = File-Length (Join-Path $dir "stage0.bin")
    $residentLength = File-Length (Join-Path $dir "system.bin")
    Write-Host "6502 size report"
    Report-File "ROM burn" (Join-Path $romDir "rom_burn.bin")
    Report-File "STAGE0.BIN" (Join-Path $dir "stage0.bin")
    if ($null -ne $sysLength) {
        $sysEnd = $sysLoad + $sysLength - 1
        $lowLimit = 0x7000
        $remaining = $lowLimit - $sysLoad - $sysLength
        Write-Host ("  stage range  `${0:X4}-`${1:X4}" -f $sysLoad, $sysEnd)
        Write-Host ("  before list  {0,6} bytes" -f $remaining)
    }
    Report-File "SYSTEM.BIN" (Join-Path $dir "system.bin")
    if ($null -ne $residentLength) {
        $residentEnd = $residentLoad + $residentLength - 1
        $residentLimit = 0xFE00
        $remaining = $residentLimit - $residentLoad - $residentLength
        Write-Host ("  system range `${0:X4}-`${1:X4}" -f $residentLoad, $residentEnd)
        Write-Host ("  before I/O   {0,6} bytes" -f $remaining)
    }
    Report-ComFiles $dir
    Report-6502-App-Reserve $dir
}

function Report-Z80 {
    $dir = Join-Path $OutDir "z80"
    $romDir = Join-Path (Join-Path $OutDir "rom") "z80"
    $sysLoad = Convert-Number $SysLoadZ80
    $sysOrg = Convert-Number $SysOrgZ80
    $stageLength = File-Length (Join-Path $dir "stage0.bin")
    $sysLength = File-Length (Join-Path $dir "system.bin")
    Write-Host "Z80 size report"
    Report-File "ROM burn" (Join-Path $romDir "rom_burn.bin")
    Report-File "ROM payload" (Join-Path $romDir "rom.bin")
    Report-File "STAGE0.BIN" (Join-Path $dir "stage0.bin")
    if ($null -ne $stageLength) {
        $stageEnd = $sysLoad + $stageLength - 1
        $stageLimit = 0xFC00
        $remaining = $stageLimit - $sysLoad - $stageLength
        Write-Host ("  stage range  `${0:X4}-`${1:X4}" -f $sysLoad, $stageEnd)
        Write-Host ("  stage free   {0,6} bytes" -f $remaining)
    }
    Report-File "SYSTEM.BIN" (Join-Path $dir "system.bin")
    if ($null -ne $sysLength) {
        $sysEnd = $sysOrg + $sysLength - 1
        $highStateStart = 0xF800
        $remaining = $highStateStart - $sysOrg - $sysLength
        $roundedLength = (($sysLength + 511) -band (-bnot 511))
        $sectorRemaining = $highStateStart - $sysOrg - $roundedLength
        $tailStart = $sysLoad -band (-bnot 511)
        $tailBytes = [Math]::Max(0, ($sysOrg + $roundedLength) - $tailStart)
        Write-Host ("  system range `${0:X4}-`${1:X4}" -f $sysOrg, $sysEnd)
        Write-Host ("  before high  {0,6} bytes" -f $remaining)
        Write-Host ("  sector room  {0,6} bytes" -f $sectorRemaining)
        Write-Host ("  stage tail   {0,6} bytes" -f $tailBytes)
    }
    Report-ComFiles $dir
}

if ($Platform -eq "6502" -or $Platform -eq "all") {
    Report-6502
}

if ($Platform -eq "all") {
    Write-Host ""
}

if ($Platform -eq "z80" -or $Platform -eq "all") {
    Report-Z80
}
