# External sources and attribution

This index distinguishes copied/adapted material, conceptual references and
unresolved provenance. Project-authored portions use GPLv3-only under the root
[LICENSE](LICENSE) and [scope statement](COPYRIGHT.md); imported material retains
its applicable terms. The repository-wide audit is complete with the explicit open facts below;
see [audit coverage/findings](docs/audit/CODE_AUDIT_FINDINGS.md).

Follow-up reviewed 2026-12-11: [source comparisons, local history, remaining
closure conditions and verification](docs/completed/audit/PROVENANCE_REVIEW.md).
Run `powershell -File scripts/verify_provenance.ps1` for offline payload and
retained-notice integrity checks. These checks do not establish missing rights.
The [2026-12-24 provenance/licensing handoff](docs/audit/PROVENANCE_PENDING.md)
records the selected follow-up, retrieval limits and concrete evidence needed
next. The [linked toolchain notice inventory](docs/audit/TOOLCHAIN_RUNTIME_NOTICES_20261224.md)
distinguishes external runtime material from project-authored source; it does
not assign an outbound project license.

| Local material | Source and disposition |
| --- | --- |
| Host terminal behavior | Edward Moy, Stephen Gildea and Thomas Dickey, XTerm Control Sequences Patch 413 (December 1, 2026), behavioral reference for the independently written terminal model/tests. No implementation, glyph or publication text imported. [Scope and source](emulator/docs/TERMINAL.md). |
| Independent CPU conformance tests | WDC W65C02S datasheet, April 8, 2022, and Zilog Z80 CPU User Manual UM008011-0816, August 2016, are behavioral specifications for `emulator/tests/test_cpu_arithmetic.c` `test_cpu_modes.c` and `test_cpu_control.c`. No code or vector data imported. Authors/links/scope: [conformance record](emulator/docs/CPU_CONFORMANCE.md). |
| Emulator CI tooling | GitHub's unmodified MIT `actions/checkout` v4.2.2 and `actions/upload-artifact` v4.6.2, pinned in `.github/workflows/emulator.yml`; not included in runtime packages. Exact upstream revisions and scope: [delivery record](emulator/docs/DELIVERY.md). |
| Emulator device and persistence behavior | Microchip AVR Instruction Set Manual DS40002198B (2021), Atmel ATtiny861A 8197C (2011); Hitachi HD44780U ADE-207-272(Z) Rev. 0.0; Microchip MCP7940N DS20005010J; SD Association Physical Layer Simplified Specifications 7.10 and 3.01; Microsoft Win32 profile API documentation; NIST FIPS 180-4 (August 2015). Independently written LCD/RTC/SD, settings and SHA-256 implementations; no implementation or vendor ROM data imported. Authors, links, local consumers and limitations: [device references](emulator/docs/DEVICE_REFERENCES.md). Publication terms are not assigned to project-authored implementations. |
| Emulator W65C02S/Z80 cores | Andre Weissflog's [floooh/chips](https://github.com/floooh/chips), pinned at `f2b6715cbfe80bb796f38f96b6f5c248e5c85558`. Vendored headers, embedded/transitive credits and zlib notices are retained. Exact hashes and limits: [provenance](emulator/third_party/chips/README.md), [license](emulator/third_party/chips/LICENSE). |
| Emulator translated VERA rules/tables | Frank van den Hoef's VERA RTL, copyright 2022, MIT; pinned rev4-clean `65bd5378df14f63354c74bbf189820299debd834` and R48 address/FX, audio and layer rules at `9e05b13db19a6ffa143d12c4458c8ce7c531bfeb` (FX author `mooinglemur`). [Reference/translation record](emulator/third_party/vera-reference/README.md), [license](emulator/third_party/vera-reference/LICENSE), [R48 oracle and hashes](emulator/docs/FX_RTL.md). Keep both VERA and CPU notices with distributed emulator packages. |
| `src/drivers/agfa_font_code437.c` | The user identified [Adrian Black's Agfa project](https://github.com/misterblack1/agfa_compugraphics_9000ps); its `agfa-monitor/vera/font_code437_8x8.bin` at `c99f9e17acc412d7bef01c86533682d946224125` matches all 2048 glyph bytes. Byte SHA256: `5F7E004A6C52D55A6B5BF7FDFFDA22F6858A5F2B3EB1BB42CA3C6C3AEA0712EC`. This confirms the immediate source, not the font's original author/license. The upstream README describes educational/preservation purposes without an explicit font license; that question remains open. Do not label it public domain or MIT by inference. |
| ROM palette in `driver_vera_text.c` and `assets/vera/default_palette.bin` | Now explicitly sourced from Frank van den Hoef's MIT-licensed VERA `palette_ram.mem` at `9e05b13db19a6ffa143d12c4458c8ce7c531bfeb`, freshly compared on 2026-12-24: all 512 bytes match the existing array/reference. [Exact source/notice evidence](docs/audit/PALETTE_PROVENANCE_20261224.md), [retained MIT notice](assets/vera/LICENSE.vera). The previous Agfa source comparison remains historical; colors and ROM bytes are unchanged. This resolves the palette source/notice record and does not resolve the separate Agfa font terms. |
| Legacy 6502 ROM runtime examples | Bruce Reidenbach's [Defining a Custom cc65 Target](https://cc65.github.io/doc/customizing.html). Instructions in `crt0.s`, `interupt.s`, `vectors.s`, `wait.s` match its source at `1380f3b1ca380a0467b297453e9a9df731eb0f12`, ignoring whitespace/comments. [Local record](src/platform/6502/rom/runtime/README.md), [retained cc65 notice](src/platform/6502/rom/runtime/LICENSE.cc65). The original example import revision remains unknown. Archive composition is now verified: cc65 `supervision.lib` at `cc3c40c54e51b2d9a22b63c85c418a2b11763377` with only `crt0.o` customized; the source rebuild produces the exact accepted ROM. [Evidence and recipe](docs/completed/audit/RUNTIME_6502_PROVENANCE.md). |
| MOD tracker behavior | [ProTracker replayer reference](https://github.com/8bitbubsy/pt2-clone/blob/master/src/pt2_replayer.c) is the documented behavior reference for bounded effect semantics. [Local contract](docs/audio/MODPLAY.md). Referencing semantics is not a claim that this upstream implementation was imported or its license applies to unrelated project code. |
| PS/2 mouse protocol | Firmware's [existing reference record](src/firmware/Input/README.md) cites Linux mouse negotiation and Microchip/Cypress timing documents. These are protocol/timing references, not a declaration of an imported Linux driver. |
| PS/2 keyboard protocol and input recovery | Digilent and Semtech scan-code tables and Linux `atkbd` status handling are protocol references for the independently written firmware. [Reference links, implementation scope and tests](docs/completed/audit/ATTINY_INPUT_RECOVERY.md#protocol-references). No Linux driver code was imported. |
| SIEVE | [PlummersSoftwareLLC/Primes](https://github.com/PlummersSoftwareLLC/Primes) is conceptual inspiration; the local C/native implementations are independently written. [Differences and source map](docs/performance/SIEVE.md#attribution-and-human-source-map). |

Additional unresolved source records found during the remaining audit:

- `src/drivers/font_code437_8x8.bin` is the same 2048-byte Agfa font payload
  identified above (same SHA256). It is source/reference data, not an additional
  linked ROM font. Its original-author/terms exception is identical to the C
  initializer's; neither copy receives a project-authored license by inference.

- `emulator/src/devices/lcd.c` contains a conventional printable 5x7 glyph
  table without a recorded immediate source, author or license. Similarity to
  other classic display fonts is insufficient evidence to assign their terms.
  A full comparison with pinned Adafruit GFX differs in 41 of 95 glyphs and
  does not identify the source. The representative font is also not a claim
  of the installed LCD CGROM.
- `src/drivers/driver_vera_sd.c` comments identify X16 ROM behavior as a
  reference for response sampling, negotiation and speed switching. The exact
  consulted file/revision and whether any original material was adapted were
  not recorded; no copied-code origin or new license is inferred here.
  The follow-up pins `X16Community/x16-rom` `fat32/sdcard.s` at
  `fbe32a60704f555c0515fe8d3cb76857eb56d670` as a behavioral comparison
  (Frank van den Hoef, 2020; upstream BSD-2-Clause component policy).
  This is not a recovered original import revision or a license assignment
  to the local driver. The five references already exist in its first commit.
- `src/load/lcdtest.asm`, the optional legacy `z80_load` bring-up target,
  credits **Dincer Aydin** for `bfcheck`. The published
  [v_scroll.asm listing](http://www.dinceraydin.com/files/v_scroll_asm.htm)
  corroborates the sequence; the local nibble busy test is adapted. The exact
  originally consulted version and license remain unknown. Preserve that
  credit; do not infer permission from its
  presence. Normal ROM/OS/apps use the shared HD44780 driver instead.

These records do not resolve the provenance questions. Keep the gaps visible in any
redistribution review; source inspection cannot reconstruct missing history.

Generated GAL/CPLD fitter reports carry tool-vendor notices. They are build
artifacts beside the maintained PLD inputs, not evidence that the logic was
authored by the tool vendor. The source audit inventories them separately.
Local test music is not redistributed in Git; its scoped hashes and usage are
recorded in [MODPLAY's manifest](docs/audio/MODPLAY_MANIFEST.csv).

Before adding reused code, preserve its applicable notices and record its actual
source, author/version, affected files and modifications nearby. When provenance
or redistribution terms are unknown, record that uncertainty rather than invent
an attribution or license. No messages to upstream authors have been sent.

External emulator CPU test data, added 2026-12-22: MIT SingleStepTests/65x02
(Thomas Harte et al., revision `2f6980a2d95757486c7bee24355c360e40e2a224`) and
SingleStepTests/z80 (contributors, revision
`ebe1875d48f374bcfd4b505d8eb8ee751568b5f7`). Selected, combined and compressed
fixtures live in `emulator/tests/vectors/`, with both upstream licenses retained.
No generator or CPU implementation is imported by this addition. Authors,
upstream links, exact selection, affected harness files and unresolved oracle
boundaries are recorded in [VECTOR_TESTS](emulator/docs/VECTOR_TESTS.md).

The optional [adapter firmware fixture](emulator/docs/ADAPTER_FIRMWARE.md)
uses an external pinned simavr checkout with its GPL notices. It adds a local
ATtiny861A GPIO and interrupt model for testing. The source tree and packages
do not include simavr.
