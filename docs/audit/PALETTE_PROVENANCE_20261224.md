# Byte-identical licensed palette source

The current 512-byte palette is now explicitly sourced from Frank van den Hoef's
MIT-licensed VERA repository at `9e05b13db19a6ffa143d12c4458c8ce7c531bfeb`.
This resolves the palette's usable source/notice record without changing its
colors, C initializer, reference binary, compiled ROMs or accepted display.
It does not reconstruct the earlier Agfa import history or license its font.

On 2026-12-24, freshly retrieve these three files from the same pinned commit:

| Source | SHA256 |
| --- | --- |
| [fpga/source/palette_ram.mem](https://github.com/jburks/vera-module/blob/9e05b13db19a6ffa143d12c4458c8ce7c531bfeb/fpga/source/palette_ram.mem) | `B361DDB23668CFC76E2CDDADCF234215E3211880CD7E54928B0F48AE4D0B4CC0` |
| [fpga/source/tools/generate_palette.c](https://github.com/jburks/vera-module/blob/9e05b13db19a6ffa143d12c4458c8ce7c531bfeb/fpga/source/tools/generate_palette.c) | `CA512932EAD52C23660890B4903A0F89C516B1FA928C01EBF3D41A7DCC13DC57` |
| [LICENSE](https://github.com/jburks/vera-module/blob/9e05b13db19a6ffa143d12c4458c8ce7c531bfeb/LICENSE) | `85EB364D52C3EEF12F4AE0BD61970DBD415F411F1BC3ACB4ACC63C77638BE15E` |

The palette has exactly 256 four-hex-digit words. Convert each word to its low
byte followed by its high byte. All 512 resulting bytes equal both
`assets/vera/default_palette.bin` and the existing `vera_palette_data` C array.
The binary hash remains
`8405B23C61D7A8CCC7D92E6595D1C43C9F772E35EC66296C8ABFC1139F5CF52C`.
The retrieved notice is byte-identical to the already retained VERA MIT notice;
an exact copy now lives at [assets/vera/LICENSE.vera](../../assets/vera/LICENSE.vera)
so the OS palette's notice does not depend on packaging an emulator directory.

The upstream generator identifies its first 16 entries as a Commodore palette,
then a 16-entry gray ramp and eight hues/four saturations/seven brightnesses.
No generator code or tool-vendor RAM wrapper is imported. The authoritative
source here is the pinned palette data plus its applicable repository notice,
not a guessed license based on conventional color values or partial similarity.

The earlier Agfa palette comparison remains valid historical evidence. The
licensed VERA source supplies the same complete payload; selecting it is an
explicit source change, not a new attribution inferred for the Agfa repository.
Keep Frank van den Hoef's 2022 copyright and MIT notice with these palette bytes.
At this palette comparison, the Agfa font terms were separately unresolved.
The subsequent authorized [font replacement](PROVENANCE_CLOSURE_20261224.md)
removes both former copies from current source and retains this historical finding.

Local retrievals: `output/experiments/provenance-20261224/`. The receipt
`output/logs/capacity-20261224/palette-provenance.json` records the three hashes,
512-byte equality and timestamp. Normal builds remain offline. The existing
asset/provenance checks validate the unchanged C/binary payloads; this
documentation/notice correction needs no repeat graphics/hardware acceptance.
