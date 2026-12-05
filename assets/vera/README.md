# ROM palette reference

`default_palette.bin` contains all 256 VERA colors (two bytes per color), from
Adrian Black's [Agfa monitor palette](https://github.com/misterblack1/agfa_compugraphics_9000ps/blob/c99f9e17acc412d7bef01c86533682d946224125/agfa-monitor/vera/palette.inc).
SHA256: `8405B23C61D7A8CCC7D92E6595D1C43C9F772E35EC66296C8ABFC1139F5CF52C`.
The upstream data's original author/license remains unresolved; see
[THIRD_PARTY.md](../../THIRD_PARTY.md). This reference does not assign new terms.

The ROM C initializer is checked by `scripts/test_vera_assets.ps1`; the
`audit-palette` emulator guest case compares the boot upload against this file.
The former initializer was truncated: 456 explicit bytes in an already allocated
512-byte array. Restoring the complete table costs no additional ROM data space.
