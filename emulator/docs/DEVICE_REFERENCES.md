# Device behavioral references

Emulator development resumed by explicit user instruction, 2026-12-11.
These specifications inform independently written models and tests; no vendor
implementation, ROM, glyph data or license is imported by these references.
Existing imported CPU/VERA notices remain in [THIRD_PARTY](../../THIRD_PARTY.md).

Independent CPU conformance fixtures added 2026-12-22 use WDC's W65C02S
datasheet (April 8, 2022) and Zilog's Z80 CPU User Manual UM008011-0816
(August 2016) solely as behavioral specifications. No code or vector dataset
was imported. Authors, links, local consumer and explicit coverage exclusions:
[CPU_CONFORMANCE](CPU_CONFORMANCE.md). Consumers are `tests/test_cpu_arithmetic.c`
and `tests/test_cpu_modes.c`; addressing, word arithmetic and rotate semantics
use the same revisions. The Zilog manual's HTML mirror consulted for this
extension is linked in that record; no mirror code/data/text is imported.

| Reference | Author / revision | Local consumers and scope |
| --- | --- | --- |
| [XTerm Control Sequences](https://invisible-island.net/xterm/ctlseqs/ctlseqs.html) | Edward Moy; revisions Stephen Gildea and Thomas Dickey, Patch 413, December 1, 2026 | Independent `src/frontend/terminal.c` and tests; cursor/edit/erase/margin/SGR behavior. No source, glyphs or publication text imported. [Bounded contract](TERMINAL.md). |
| [HD44780U datasheet](https://cdn-shop.adafruit.com/datasheets/HD44780.pdf) | Hitachi, ADE-207-272(Z), September 1999, Rev. 0.0 | `src/devices/gpio.c`, `lcd.c`, LCD tests: RAM addressing, instruction/shift/read behavior and custom-character geometry. Nominal instruction deadlines remain a deterministic profile, not measured module timing. Installed CGROM stays unidentified. |
| [MCP7940N datasheet](https://ww1.microchip.com/downloads/aemDocuments/documents/MPD/ProductDocuments/DataSheets/MCP7940N-Battery-Backed-I2C-RTCC-with-SRAM-20005010J.pdf) | Microchip Technology, DS20005010J, 2011–2022 | RTC register, calendar, alarm, power and I2C behavior. Silicon startup delay and analog oscillator behavior require separate physical evidence. |
| [WritePrivateProfileStringA](https://learn.microsoft.com/windows/win32/api/winbase/nf-winbase-writeprivateprofilestringa) | Microsoft, Win32 API documentation, consulted 2026-12-11 | `src/frontend/desktop/settings.c`: cache flush may return zero on success; actual file flush and replacement failures remain checked. API documentation is a behavioral reference, not imported implementation code. |

Record each new external source here or in its maintained domain record with
author/version, local modifications and applicable notices. Do not assign these
specifications' publication terms to independently written project code.

Storage/hash references added 2026-12-11:

- NIST [FIPS 180-4, August 2015](https://nvlpubs.nist.gov/nistpubs/FIPS/NIST.FIPS.180-4.pdf),
  sections 4.2.2/5/6.2: independently implemented SHA-256 in `src/core/hash.c`.
  No external implementation imported; constants follow the standard.
- SD Association [Physical Layer Simplified Specification, version 7.10](https://www.sdcard.org/cms/wp-content/themes/sdcard-org/dl.php?f=Part1_Physical_Layer_Simplified_Specification_Ver7.10.pdf),
  SPI command/address/CSD semantics: independent `src/devices/sd.c` model.
  This reference imports no SD firmware or implementation. Small development
  images remain explicitly synthetic; nominal busy timing is unmeasured.

Protocol review, 2026-12-22: `rtc.c` now derives MFP output from the running
divider, applying trim except on the direct 32768-Hz setting (MCP7940N section
5.5.1); clock stop/restart no longer inherits absolute host-time phase. The
integer-nanosecond waveform is still a deterministic profile, not measured
oscillator startup or electrical timing. `sd.c` continues shifting pending
MISO data while assembling CMD12 on MOSI. Independent device fixtures cover
that full-duplex stop, known command CRCs, rejected payload CRC retention and
retry, plus complete LCD busy writes/status/data reads. No vendor code or
additional reference data is imported by these corrections.

SD register checks follow the same Physical Layer Simplified Specification
v7.10. The modeled SPI profile reports OCR capacity only after initialization,
returns an SDv2 SCR on ACMD51, and distinguishes ACMD13 SD Status data from the
ordinary CMD13 R2 response. CMD6 advertises default functions only, and CMD8
echoes arbitrary check patterns with the selected voltage indication. Fixtures
check status payloads, CRC16 and initialized versus idle behavior. Other
unsupported commands remain outside the profile.

Multi-block SPI recovery follows the same v7.10 data-response and stop-token
rules. Rejected data produces a CRC/write error token and leaves no programming
busy period. It ends the data phase so the host can issue CMD12. Successful
blocks remain written to the overlay. The normal stop token and chip-select
release clear the transfer's write state.

ACMD22 returns the successful-block count from the most recent write command
as four big-endian bytes with CRC16. A rejected payload preserves the count
of preceding accepted blocks. Power reset clears it. Snapshots use a format-2
extension when the count is nonzero and continue loading format-1 files.

Erase behavior in `src/devices/sd.c` and its independent device tests additionally
consulted SD Group/SD Association [Physical Layer Simplified Specification 3.01,
May 18, 2010](https://community.nxp.com/pwmxy87654/attachments/pwmxy87654/kinetis/28816/1/Simplified_Physical_Layer_Spec_3.01.pdf),
sections 4.3.5 and 7.3. CMD32/CMD33 delimit an inclusive range; CMD38 uses
overlay-only zero fill. R1 reports sequence, range and cancellation errors;
CMD13 reports and clears write-protected erase skips. This is an independently
written behavioral implementation, with no publication text or vendor code
imported. Optional discard/secure erase, lock/password and native SD modes
remain unsupported. The fixed 250 microsecond busy duration is a development
profile, not measured flash timing.

## SPI command completion review, 2026-12-23

CMD27 now programs the 16-byte CSD payload with CRC checking, immutable-field
validation and one-way COPY/permanent-WP bits. Temporary protection can be
cleared through CMD27; protected sectors reject writes/erase. CS release or
power loss discards partial register programming. Completed register settings
survive emulated power cycling and format-9 snapshots; sector-only overlay
files do not contain card registers. Reopening a card creates fresh registers.

The independent implementation/tests use the same SD Association v7.10,
sections 4.3.4, 5.3 and 7.3; the consulted [HTML mirror](https://studylib.net/doc/25376201/part1-physical-layer-simplified-specification-ver7.10)
adds no imported code or publication text. The CSD now reports 512-byte writes,
single-block erase and matching class bits in both capacity modes. Lock class
7 is cleared because password commands are unsupported. This synthetic profile
does not claim complete SDHC standards compliance.

| Commands | Modeled behavior |
| --- | --- |
| CMD0/8/55, ACMD41, CMD58/59 | Reset, initialization, voltage/OCR, CRC policy |
| CMD6/9/10/13/16 | Default function query, CSD/CID, status, fixed block size |
| CMD17/18/12 | Single/multiple read and full-duplex stop |
| CMD24/25, ACMD22/23 | Overlay writes, successful count, pre-erase hint |
| CMD27/32/33/38 | CSD programming and overlay erase |
| ACMD13/51 | SD Status and SCR |
| Other indices | Illegal-command response; no media/register change |

Fixtures exercise forty unsupported indices and rejected CSD changes without
changing the base image. Native SD/UHS/SDIO, vendor commands, passwords and
physical flash timing remain outside this development SPI profile.
