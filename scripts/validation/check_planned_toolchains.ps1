# Discovery only: finding executables does not validate an ABI or ROM build.
[CmdletBinding()]
param(
    [ValidateSet('All', '6809', '808x', '68000')]
    [string]$Target = 'All',
    [string]$WslDistribution,
    [switch]$Strict
)

$ErrorActionPreference = 'Stop'
$checks = @(
    @{ Target = '6809'; Command = 'cmoc'; Role = 'C compiler'; Baseline = $true },
    @{ Target = '6809'; Command = 'lwasm'; Role = 'assembler'; Baseline = $true },
    @{ Target = '6809'; Command = 'lwlink'; Role = 'linker'; Baseline = $true },
    @{ Target = '6809'; Command = 'lwar'; Role = 'archiver'; Baseline = $true },
    @{ Target = '808x'; Command = 'wcc'; Role = '16-bit C compiler'; Baseline = $true },
    @{ Target = '808x'; Command = 'wasm'; Role = 'OMF assembler'; Baseline = $true },
    @{ Target = '808x'; Command = 'wlink'; Role = 'linker'; Baseline = $true },
    @{ Target = '808x'; Command = 'wlib'; Role = 'librarian'; Baseline = $true },
    @{ Target = '808x'; Command = 'nasm'; Role = 'optional flat-ROM assembler'; Baseline = $false },
    @{ Target = '68000'; Command = 'm68k-elf-gcc'; Role = 'C compiler'; Baseline = $true },
    @{ Target = '68000'; Command = 'm68k-elf-as'; Role = 'assembler'; Baseline = $true },
    @{ Target = '68000'; Command = 'm68k-elf-ld'; Role = 'linker'; Baseline = $true },
    @{ Target = '68000'; Command = 'm68k-elf-objcopy'; Role = 'ROM conversion'; Baseline = $true },
    @{ Target = '68000'; Command = 'm68k-elf-objdump'; Role = 'instruction audit'; Baseline = $true },
    @{ Target = '68000'; Command = 'vc'; Role = 'alternative vbcc driver'; Baseline = $false },
    @{ Target = '68000'; Command = 'vbccm68k'; Role = 'alternative vbcc backend'; Baseline = $false },
    @{ Target = '68000'; Command = 'vasmm68k_mot'; Role = 'alternative assembler'; Baseline = $false },
    @{ Target = '68000'; Command = 'vlink'; Role = 'alternative linker'; Baseline = $false }
)

if ($WslDistribution -and -not (Get-Command wsl.exe -CommandType Application -ErrorAction SilentlyContinue)) {
    throw 'WSL is unavailable. Install/configure it separately, or omit -WslDistribution for native discovery.'
}

$results = foreach ($check in $checks) {
    if ($Target -ne 'All' -and $check.Target -ne $Target) { continue }
    $location = $null
    $hostKind = 'native'
    if ($check.Target -eq '6809' -and $WslDistribution) {
        # No shell interpolation; distribution and command are separate arguments.
        $hostKind = "WSL:$WslDistribution"
        $lookup = & wsl.exe --distribution $WslDistribution --exec which $check.Command 2>$null
        if ($LASTEXITCODE -eq 0) { $location = ($lookup -join '').Trim() }
    } else {
        $found = Get-Command $check.Command -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
        if ($found) { $location = $found.Source }
    }
    [PSCustomObject]@{
        Target = $check.Target
        Tool = $check.Command
        Role = $check.Role
        Host = $hostKind
        Baseline = $check.Baseline
        Status = if ($location) { 'found' } else { 'missing' }
        Location = if ($location) { $location } else { '-' }
    }
}
$results | Format-Table -AutoSize
Write-Host 'Planned ports only; discovery does not compile or validate firmware.'
Write-Host 'For WSL CMOC: -Target 6809 -WslDistribution <installed distro name>.'
if ($Strict -and @($results | Where-Object { $_.Baseline -and $_.Status -eq 'missing' }).Count) {
    throw 'Selected evaluation baseline is incomplete. See docs/toolchains/PLANNED_CPU_TOOLCHAINS.md.'
}
