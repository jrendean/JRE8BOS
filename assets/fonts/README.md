# CP437 font source and reproducible mapping

The current 2048-byte font replaces the former Agfa-sourced payload with
**Alexey Frunze's 512_8 bold**, explicitly released under the Unlicense.
User authorization, 2026-12-24, permits licensed font replacements and retirement
of unused legacy code. This changes character shapes, not the CP437 byte API.

Upstream: [alexfru/512_8](https://github.com/alexfru/512_8/tree/fb7ac0e226b5a285aa10cdd60e32e81133859cab),
revision `fb7ac0e226b5a285aa10cdd60e32e81133859cab`.
The exact `512_8_bold.fnt`, Unicode `.tab` and [LICENSE](alexfru/LICENSE) are
retained under `alexfru/`. Their pinned hashes are in the closure manifest.
No original glyph data from the retired Agfa font is used.

Run `powershell -File scripts/build/generate_fonts.ps1` from the repository root;
`-VerifyOnly` checks reproducibility without writing. It uses the supplied
Unicode mapping to put glyphs in CP437 order, including all box-drawing codes.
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
