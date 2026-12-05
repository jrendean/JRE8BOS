param(
    [Parameter(Mandatory = $true)]
    [ValidateSet("6502", "z80")]
    [string]$Platform,

    [string]$OutDir = "output/experiments/compiler-flags"
)

$logRoot=Join-Path $OutDir 'logs'
New-Item -ItemType Directory -Force -Path $logRoot | Out-Null

function Run-Build([string]$target, [string]$varName, [string]$flags, [string]$binPath) {
    $log = Join-Path $logRoot ("sweep_{0}_{1}.log" -f $Platform, ([Math]::Abs($flags.GetHashCode())))
    $args = @($target, "OUTDIR=$OutDir", "$varName=$flags")

    & make @args *> $log
    if ($LASTEXITCODE -ne 0) {
        [pscustomobject]@{
            Flags = $flags
            Size = $null
            Status = "fail"
            Log = $log
        }
        return
    }

    [pscustomobject]@{
        Flags = $flags
        Size = (Get-Item $binPath).Length
        Status = "ok"
        Log = $log
    }
}

if ($Platform -eq "6502") {
    $target = "system_6502"
    $varName = "CL65_OPT_FLAGS"
    $binPath = Join-Path (Join-Path $OutDir "6502") "system.bin"
    $default = "-Os"
    $cases = @(
        "-Os",
        "-O",
        "-O -Oi",
        "-Os -Oi",
        "-O -Or",
        "-Os -Or",
        "-O -Oi -Or",
        "-Os -Oi -Or"
    )
} else {
    $target = "system_z80"
    $varName = "Z88DK_OPT_FLAGS"
    $binPath = Join-Path (Join-Path $OutDir "z80") "system.bin"
    $default = "-SO3 --opt-code-size"
    $cases = @(
        "-SO3 --opt-code-size",
        "-SO2 --opt-code-size",
        "-SO3",
        "-SO2",
        "-SO1 --opt-code-size"
    )
}

Write-Host "$Platform compiler flag sweep"
$results = foreach ($case in $cases) {
    Run-Build $target $varName $case $binPath
}

$results |
    Sort-Object @{ Expression = { if ($null -eq $_.Size) { [int]::MaxValue } else { [int]$_.Size } } } |
    ForEach-Object {
        if ($_.Status -eq "ok") {
            "{0,6} bytes  {1}" -f $_.Size, $_.Flags
        } else {
            "FAILED       {0}  log {1}" -f $_.Flags, $_.Log
        }
    }

if ($cases[0] -ne $default) {
    Run-Build $target $varName $default $binPath | Out-Null
} else {
    Run-Build $target $varName $default $binPath | Out-Null
}
