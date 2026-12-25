param(
    [string]$ToolRoot = $(if ($env:JRE8BOS_TOOLROOT) { $env:JRE8BOS_TOOLROOT } else { "C:\JRE8BOS-Tools" }),
    [switch]$IncludePlanned,
    [switch]$Quiet
)

$resolvedRoot = [IO.Path]::GetFullPath($ToolRoot)
$env:JRE8BOS_TOOLROOT = $resolvedRoot

$candidatePaths = @(
    (Join-Path $resolvedRoot "make\bin"),
    (Join-Path $resolvedRoot "cc65\bin"),
    (Join-Path $resolvedRoot "z88dk\bin"),
    (Join-Path $resolvedRoot "avr8-gnu-toolchain\bin"),
    (Join-Path $resolvedRoot "avrdude"),
    (Join-Path $resolvedRoot "openocd\bin"),
    (Join-Path $resolvedRoot "minipro")
)

if ($IncludePlanned) {
    $candidatePaths += @(
        (Join-Path $resolvedRoot "cmoc\bin"),
        (Join-Path $resolvedRoot "lwtools\bin"),
        (Join-Path $resolvedRoot "watcom\binnt64"),
        (Join-Path $resolvedRoot "watcom\binnt"),
        (Join-Path $resolvedRoot "nasm"),
        (Join-Path $resolvedRoot "m68k-elf\bin"),
        (Join-Path $resolvedRoot "vbcc\bin")
    )
    $watcomRoot = Join-Path $resolvedRoot "watcom"
    if (Test-Path -LiteralPath $watcomRoot -PathType Container) {
        $env:WATCOM = $watcomRoot
    }
    $vbccRoot = Join-Path $resolvedRoot "vbcc"
    if (Test-Path -LiteralPath $vbccRoot -PathType Container) {
        $env:VBCC = $vbccRoot
    }
}

$existingPaths = @($candidatePaths | Where-Object { Test-Path -LiteralPath $_ })
$currentPaths = @($env:Path -split ';' | Where-Object { $_ })
$env:Path = (@($existingPaths + $currentPaths) | Select-Object -Unique) -join ';'

$zccConfig = Join-Path $resolvedRoot "z88dk\lib\config"
if (Test-Path -LiteralPath $zccConfig) {
    $env:ZCCCFG = $zccConfig
}

if ($Quiet) { return }

$checks = @(
    @{ Component = "GNU Make"; Command = "make"; RequiredBy = "all make targets" },
    @{ Component = "cc65"; Command = "cl65"; RequiredBy = "6502" },
    @{ Component = "z88dk"; Command = "zcc"; RequiredBy = "Z80" },
    @{ Component = "AVR GCC"; Command = "avr-gcc"; RequiredBy = "ATtiny build" },
    @{ Component = "AVR objcopy"; Command = "avr-objcopy"; RequiredBy = "ATtiny build" },
    @{ Component = "AVR size"; Command = "avr-size"; RequiredBy = "ATtiny build" },
    @{ Component = "AVRDUDE"; Command = "avrdude"; RequiredBy = "ATtiny ISP programming" },
    @{ Component = "OpenOCD"; Command = "openocd"; RequiredBy = "optional ATF1504 JTAG" },
    @{ Component = "minipro"; Command = "minipro"; RequiredBy = "optional EEPROM programming" },
    @{ Component = "WinCUPL (GAL)"; Path = "C:\Wincupl\WinCupl\Wincupl.exe"; RequiredBy = "GAL equations and JEDEC" },
    @{ Component = "WinCUPL2 (CPLD)"; Path = "C:\WinCUPL2\WinCUPL.exe"; RequiredBy = "ATF1504 equations and JEDEC" },
    @{ Component = "ATMISP7"; Path = "C:\ATMISP7\ATMISP.exe"; RequiredBy = "ATF1504 JED-to-SVF" },
    @{ Component = "XGPro"; Path = "C:\Xgpro\Xgpro.exe"; RequiredBy = "GAL, ROM, and ATtiny programming" },
    @{ Component = "Zadig"; Path = (Join-Path $resolvedRoot "zadig\zadig-2.9.exe"); RequiredBy = "FT232H WinUSB driver" }
)

$results = foreach ($check in $checks) {
    if ($check.Path) {
        $found = if (Test-Path -LiteralPath $check.Path -PathType Leaf) {
            Get-Item -LiteralPath $check.Path
        } else {
            $null
        }
    } else {
        $found = Get-Command $check.Command -ErrorAction SilentlyContinue | Select-Object -First 1
    }
    [PSCustomObject]@{
        Component = $check.Component
        Status = if ($found) { "found" } else { "missing" }
        Location = if ($found) {
            if ($found.Source) { $found.Source } else { $found.FullName }
        } else { "-" }
        RequiredBy = $check.RequiredBy
    }
}

Write-Host "JRE8BOS_TOOLROOT=$resolvedRoot"
$results | Format-Table -AutoSize
Write-Host "Dot-source this script so PATH changes remain in the current shell:"
Write-Host "  . .\scripts\utils\activate_toolchain.ps1"
if ($IncludePlanned) {
    & (Join-Path $PSScriptRoot "../validation/check_planned_toolchains.ps1")
}
