param(
    [Parameter(Mandatory = $true)]
    [string]$Destination
)

$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Force -Path $Destination | Out-Null

# 16 VERA RGB12 palette entries, byte order: green/blue then red.
$palette = [byte[]]@(0x00,0x00, 0x0A,0x0F, 0xA0,0x0F, 0x0A,0x00,
                      0xA0,0x00, 0x0A,0x0A, 0xAA,0x00, 0xAA,0x0F,
                      0x55,0x05, 0xFF,0x05, 0xF0,0x0F, 0x0F,0x0F,
                      0xF0,0x00, 0x0F,0x00, 0xF0,0x0A, 0x0F,0x0A)

# Separate sprite palette bank: black outline (1) and bright white center (15).
# Background colors 0-15 cannot make the marker disappear by changing its colors.
$spritePalette = New-Object byte[] 32
$spritePalette[30] = 0xFF
$spritePalette[31] = 0x0F
$palette = [byte[]]($palette + $spritePalette)

# One original 16x16 4bpp diamond, transparent outside, with a dark outline.
$sprite = New-Object byte[] 128
for ($y = 0; $y -lt 16; $y++) {
    for ($x = 0; $x -lt 16; $x++) {
        $distance = [Math]::Abs(2 * $x - 15) + [Math]::Abs(2 * $y - 15)
        $pixel = 0
        if ($distance -le 14) { $pixel = if ($distance -ge 10) { 1 } else { 15 } }
        $offset = $y * 8 + ($x -shr 1)
        if (($x -band 1) -eq 0) { $sprite[$offset] = [byte]($pixel -shl 4) }
        else { $sprite[$offset] = [byte]($sprite[$offset] -bor $pixel) }
    }
}

[IO.File]::WriteAllBytes((Join-Path $Destination 'GAME.PAL'), $palette)
[IO.File]::WriteAllBytes((Join-Path $Destination 'GAME.SPR'), $sprite)

# Original procedural 320x240 4bpp test background; high nibble is the left pixel.
# Keep this reproducible and independent of external artwork/conversion tools.
$bitmap = New-Object byte[] (320 * 240 / 2)
for ($y = 0; $y -lt 240; $y++) {
    for ($x = 0; $x -lt 320; $x += 2) {
        $color = 1 + ((($x -shr 5) + ($y -shr 5)) % 15)
        $left = $color
        $right = $color
        if (($x -band 31) -eq 0) { $left = 6 }
        if (($y -band 31) -eq 0) { $left = 6; $right = 6 }
        if ($x -eq 0) { $left = 0 }
        if ($x -eq 318) { $right = 0 }
        if ($y -eq 0 -or $y -eq 239) { $left = 0; $right = 0 }
        $bitmap[$y * 160 + ($x -shr 1)] = [byte](($left -shl 4) -bor $right)
    }
}
[IO.File]::WriteAllBytes((Join-Path $Destination 'VBITMAP.BIN'), $bitmap)
