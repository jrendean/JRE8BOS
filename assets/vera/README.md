# ROM palette reference

`default_palette.bin` contains all 256 VERA colors (two bytes per color), now
explicitly sourced from Frank van den Hoef's MIT-licensed VERA
[`fpga/source/palette_ram.mem`](https://github.com/jburks/vera-module/blob/9e05b13db19a6ffa143d12c4458c8ce7c531bfeb/fpga/source/palette_ram.mem).
SHA256: `8405B23C61D7A8CCC7D92E6595D1C43C9F772E35EC66296C8ABFC1139F5CF52C`.
The exact upstream [MIT notice](LICENSE.vera), copyright 2022 Frank van den Hoef,
is retained. See [source/notice comparison](../../docs/audit/PALETTE_PROVENANCE_20261224.md)
and [THIRD_PARTY](../../THIRD_PARTY.md).

The earlier immediate source was Adrian Black's [Agfa monitor palette](https://github.com/misterblack1/agfa_compugraphics_9000ps/blob/c99f9e17acc412d7bef01c86533682d946224125/agfa-monitor/vera/palette.inc).
All 512 bytes are also identical to the pinned licensed VERA source, freshly
retrieved and compared on 2026-12-24. The adopted source changes no palette,
ROM or display bytes. It does not establish the Agfa repository's original
import history or resolve that project's separate CP437 font terms.

The ROM C initializer is checked by `scripts/test/test_vera_assets.ps1`; the
`audit-palette` emulator guest case compares the boot upload against this file.
The former initializer was truncated: 456 explicit bytes in an already allocated
512-byte array. Restoring the complete table costs no additional ROM data space.
