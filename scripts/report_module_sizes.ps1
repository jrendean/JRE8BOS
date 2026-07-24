param(
    [Parameter(Mandatory = $true)]
    [ValidateSet("6502", "z80")]
    [string]$Platform,

    [string]$OutDir = "output",
    [int]$Top = 20
)

function Add-Size($table, [string]$name, [string]$segment, [int]$size) {
    if (-not $table.ContainsKey($name)) {
        $table[$name] = [ordered]@{
            Module = $name
            Code = 0
            Rodata = 0
            Data = 0
            Bss = 0
            Total = 0
        }
    }

    switch -Regex ($segment) {
        "^(CODE|STARTUP|code_)" { $table[$name].Code += $size; break }
        "^(RODATA|rodata_)" { $table[$name].Rodata += $size; break }
        "^(DATA|data_)" { $table[$name].Data += $size; break }
        "^(BSS|HIGHBSS|bss_)" { $table[$name].Bss += $size; break }
    }
    $table[$name].Total += $size
}

function Normalize-Module([string]$name) {
    $module = $name
    $module = $module -replace '\\', '/'
    $module = $module -replace '^.*/', ''
    $module = $module -replace '\.\d+\.\d+\.o$', ''
    $module = $module -replace '\.o$', ''
    return $module
}

function Report-Table($table, [string]$title) {
    Write-Host $title
    $rows = $table.Values |
        Sort-Object -Property @{ Expression = { [int]$_.Total }; Descending = $true } |
        Select-Object -First $Top

    foreach ($row in $rows) {
        "{0,-28} total {1,6}  code {2,6}  ro {3,5}  data {4,4}  bss {5,5}" -f `
            $row.Module, $row.Total, $row.Code, $row.Rodata, $row.Data, $row.Bss
    }
}

function Report-6502 {
    $mapPath = Join-Path (Join-Path $OutDir "6502") "sys.map"
    $table = @{}
    $module = $null

    foreach ($line in Get-Content $mapPath) {
        if ($line -match '^(\S+):$') {
            $module = Normalize-Module $matches[1]
            continue
        }
        if ($null -ne $module -and $line -match '^\s+(\S+)\s+Offs=[0-9A-Fa-f]+\s+Size=([0-9A-Fa-f]+)') {
            Add-Size $table $module $matches[1] ([Convert]::ToInt32($matches[2], 16))
        }
    }

    Report-Table $table "6502 resident module sizes"
}

function Report-Z80 {
    $mapPath = Join-Path (Join-Path $OutDir "z80") "system.map"
    $entries = @()

    foreach ($line in Get-Content $mapPath) {
        if ($line -notmatch '^\S+\s+=\s+\$([0-9A-Fa-f]+)\s+;\s+(.+)$') {
            continue
        }

        $addr = [Convert]::ToInt32($matches[1], 16)
        $fields = $matches[2].Split(',')
        if ($fields.Count -lt 5 -or $fields[0].Trim() -ne "addr") {
            continue
        }

        $module = $fields[3].Trim()
        $section = $fields[4].Trim()
        if ($module -ne "") {
            if ($section -match '^(code_|rodata_|data_|bss_)') {
                $entries += [pscustomobject]@{
                    Addr = $addr
                    Module = Normalize-Module $module
                    Segment = $section
                }
            }
        }
    }

    $table = @{}
    $groups = $entries | Group-Object Segment
    foreach ($group in $groups) {
        $sorted = $group.Group | Sort-Object Addr
        for ($i = 0; $i -lt $sorted.Count - 1; $i++) {
            $size = $sorted[$i + 1].Addr - $sorted[$i].Addr
            if ($size -gt 0 -and $size -lt 0x4000) {
                Add-Size $table $sorted[$i].Module $sorted[$i].Segment $size
            }
        }
    }

    Report-Table $table "Z80 resident module sizes (map-derived estimate)"
}

if ($Platform -eq "6502") {
    Report-6502
} else {
    Report-Z80
}
