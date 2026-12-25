# Read-only map decoders shared by memory validation and capacity reports.
# Missing files are errors; callers decide whether an optional image is needed.
function Read-Segments($mapPath) {
    if (!(Test-Path -LiteralPath $mapPath -PathType Leaf)) { throw "Missing map file: $mapPath" }
    $segments=@{}
    foreach ($line in Get-Content -LiteralPath $mapPath) {
        if ($line -match '^\s*([A-Z0-9_]+)\s+([0-9A-Fa-f]{6})\s+([0-9A-Fa-f]{6})\s+([0-9A-Fa-f]{6})\s+') {
            $segments[$matches[1]]=@{
                Start=[Convert]::ToInt32($matches[2],16)
                End=[Convert]::ToInt32($matches[3],16)
                Size=[Convert]::ToInt32($matches[4],16)
            }
        }
    }
    return $segments
}
function Read-Symbols($mapPath) {
    if (!(Test-Path -LiteralPath $mapPath -PathType Leaf)) { throw "Missing map file: $mapPath" }
    $symbols=@{}
    foreach ($line in Get-Content -LiteralPath $mapPath) {
        if ($line -match '^\s*([A-Za-z0-9_]+)\s*=\s*\$([0-9A-Fa-f]{4})\s*;') {
            $symbols[$matches[1]]=[Convert]::ToInt32($matches[2],16)
        }
    }
    return $symbols
}
