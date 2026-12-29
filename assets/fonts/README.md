# CP437 font source and reproducible mapping

JRE8BOS Console uses 95 original drawings for printable ASCII, slots 32 to
126 in [console.hex](console.hex). Each data line has a hexadecimal slot, eight
bytes in display order and a character label. The top row comes first.
Bit 7 is leftmost. The rightmost column stays blank. Capitals and digits
occupy seven rows, most lowercase letters use five, and descenders use the
bottom row. A diagonal distinguishes zero from O. The project drawings
use GPL-3.0-only.

The remaining CP437 slots retain **Alexey Frunze's 512_8 bold** (Unlicense)
and the exceptions below. This preserves the shade patterns, contiguous box
edges and block characters used by the editor and shell.

Upstream: [alexfru/512_8](https://github.com/alexfru/512_8/tree/fb7ac0e226b5a285aa10cdd60e32e81133859cab),
revision `fb7ac0e226b5a285aa10cdd60e32e81133859cab`.
The exact `512_8_bold.fnt`, Unicode `.tab` and [LICENSE](alexfru/LICENSE) are
retained under `alexfru/`. See the [identity manifest](../../docs/audit/PROVENANCE_CLOSURE_FILES_20261224.csv) for the pinned hashes.
No original glyph data from the retired Agfa font is used.

Run `powershell -File scripts/build/generate_fonts.ps1` from the repository root;
`-VerifyOnly` checks reproducibility without writing. The generator maps extended
symbols through the supplied Unicode table, then installs the 95 console
glyphs directly by slot.
The upstream first 256 glyphs are CP850-like and cannot be copied directly.

Six cases require explicit handling: NUL is blank; negative smile, negative
bullet and negative circle invert the mapped positive glyphs; peseta and
intersection use the small original project drawings in the generator. The
upstream explicitly documents a few approximations (e.g. music symbols).
Generated outputs are [cp437.bin](cp437.bin) and the C initializer
[src/drivers/font_cp437.c](../../src/drivers/font_cp437.c). Both contain exactly
256 row-major 8-byte glyphs, high bit left, with no ROM footprint increase.

Project additions/generator use GPL-3.0-only; upstream glyphs retain the
Unlicense. New CPU ROMs require programming before physical displays show this
font. The emulator LCD has a separate sourced font and remains representative
rather than an assertion about installed LCD CGROM.
