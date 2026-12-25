# Representative LCD font

Printable ASCII 32 through 126 is extracted without pixel changes from
Adafruit Industries' classic five-column font, pinned at
`2f0b8dfb1ac8f1d8efefe6eca3d9b04dd8df4cf3`:
[source](https://github.com/adafruit/Adafruit-GFX-Library/blob/2f0b8dfb1ac8f1d8efefe6eca3d9b04dd8df4cf3/src/glcdfont.c).
The exact source and its [BSD-2-Clause notice](LICENSE) are retained here.

`scripts/build/generate_fonts.ps1` generates `emulator/src/devices/lcd_font.h` from
this source; `-VerifyOnly` checks it offline. This replaces the unknown-origin
475-byte table under the owner's 2026-12-24 replacement authorization. Some
shapes change. Bus/state/timing/CGRAM and the unresolved extended-CGROM marker
are unchanged. It is a representative font, not recovered physical LCD ROM.
Include this notice in emulator source/binary packages.
