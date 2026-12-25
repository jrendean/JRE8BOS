# Installed VERA compatibility observation

The Z80 capture is now retained independently as
`emulator/tests/vera/installed-z80-48.156.1.txt` (CRC32 `07F1A38E`). It matches
the banks/flags but not DATA read increments: 136 byte differences from the
reference are confined to increment results. The named Z80 board mode matches
all 154 controlled rows. An explicit-address RAM workload confirms absent
FX read events with working cache/nibble/transparency/multiply writes.
[Measurements, serial loader and limits](../../emulator/docs/Z80_VERA_READS.md).
Both installed SDK updates are now verified through on-card CRC32, not file
hexdumps; the user-directed same-image assumption remains unchanged.

The complete installed image is identified as R48.156.1 by matching 6502 flash
backups. The Z80 uses the same image as a user-directed working assumption;
its independently captured first 4 KiB match. Another full Z80 dump is not a
prerequisite. [Image identity and evidence](VERA_FLASH_BACKUP.md).

The older rev4 emulator masks CTRL to two bits. The public R48 source instead
exposes six DCSEL bits, banked version/FX registers and additional address-high
flags. Its version is 48.0.1, not the installed 48.156.1. Do not change just the
emulator's version string or claim that its older device model implements R48.
The public `VERA_48.0.1.BIN` release is also different (January 2025 header,
SHA-256 `614F729A5E20454A6ADF1E58B9047C9ADE058DD2E2FF3F19C6654D999D36763A`).
An installed-target observation is needed before selecting compatibility rules.

## Normal app and PC capture

`VERACOMP.COM` is a normal SDK app built for both existing CPUs. Build/stage
with `make veracomp`; no ROM, STAGE0 or SYSTEM update is needed. The staged
files are `output/sd/<cpu>/DIAG/VERACOMP.COM`; hashes are recorded at
`output/logs/vera-compat/staging.json`. The package
`output/tools/vera-compatibility.zip` contains both apps, this guide and the
PC files. Copy the CPU-specific COM onto the corresponding card.
`make test_vera_compat` generates the emulator reference JSON files under
`output/logs/vera-compat/`; restage the package with
`scripts/build/stage_vera_compat.ps1` afterward to include them in the ZIP. Comparison
is optional: omit `-CompareWith` if no reference has been generated yet.
In an unpacked ZIP, use its `scripts/` directory and the included
`6502/6502-reference.json` or `z80/z80-reference.json` for comparison instead
of the repository's `output/logs/` reference path.

Run only from an idle shell with **JP1 open throughout**. The observation:

- Reads all 64 DCSEL selections and CTRL readback, including the version page.
- Checks address-high bit readback on both ports.
- Reads DATA with all sixteen byte increments, both directions and both ports,
  including 17-bit address wrapping. It skips these reads when an extended
  controller reports an active FX address mode rather than changing that mode.
- Checks SPI control-bit readback with CS clear, including old/new mask choices.
- Restores the original CTRL, both address pointers/flags and SPI control before
  printing any report. Busy or already-selected SPI returns without any writes.

The sampling phase issues no VRAM writes, IRQ acknowledgements, audio writes,
SPI DATA access or flash command. Normal console output follows sampling and
uses the OS's usual VERA text output. This is a bounded digital observation,
not a logic-analyzer capture or proof of physical bus timing/FX correctness.

With the 6502 board at its root shell prompt on COM3 and other terminal software
closed, run from the repository root:

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\utils\capture_vera_compat.ps1 -Port COM3 -OutFile .\output\vera-compat-6502.json -CompareWith .\output\logs\vera-compat\6502-reference.json
```

For Z80 use COM4 and the Z80 reference/output filename. There are no jumper
prompts or speed changes. The script launches the app twice, validates both
complete CRC-protected reports, compares controlled observations and runs DIR.
Reports and raw serial evidence are saved without printing a long register
dump. Existing output/log files are protected. A failed report preserves the
available raw serial text and closes the port.

The comparison deliberately excludes initial address pointers and CTRL's
address-port selection; those depend on console state. It ignores DC_VIDEO's
volatile field bit, including old-controller aliases. All implemented DCSEL
bits, observed bank data, address-high masks, completed increments and SPI
readbacks remain compared. A changed increment-skip flag is itself reported.
Bank values can include legitimate firmware/reset/display differences; the
comparison records them for analysis rather than declaring the board wrong.

## Report contract and software acceptance

The report is delimited by `VERACOMP1 BEGIN` and `VERACOMP1 END <CRC32>`.
Exactly 158 ordered records contain uppercase two-digit hex bytes:
META; two ADDR; 64 BANK; nine HIGH and 32 INC per port; eight SPI; RESTORE.
Each row's numeric bytes, including its numeric keys, are appended in report
order to CRC32/ISO-HDLC. Labels/newlines are excluded. The parser requires
the exact row order/length/keys and checks the complete CRC before comparison.
Malformed, reordered, duplicated and truncated reports are rejected.

`make test_vera_compat` runs the actual COM files through the existing emulator,
twice per CPU with cached bare-name loading, followed by DIR and base-image
preservation. `scripts/test/test_vera_compat.ps1` expects the apps already built.
The focused CTest `vera_compat_probe` runs the shared sampling C through the
production rev4 device and an independent synthetic banked-register fixture;
the synthetic fixture is not an R48 device implementation or hardware oracle.
It asserts restoration, wrap behavior, active-FX skipping, permitted writes
and busy/selected-SPI failure guards. The PC tests reuse actual guest reports
and exercise the real capture entry with only the external serial constructor
replaced in a private copy. No physical serial device is opened by these tests.

Evidence (targeted only):

- `output/logs/emulator-vera-compat-targeted.log`: production and synthetic sampling fixtures.
- `output/logs/vera-compat-guests.log`: both actual guests, cached launches and DIR.
- `output/logs/vera-compat-reports.log`: strict parsing, CRC and comparison.
- `output/logs/vera-compat-pc-capture.log`: real PC entry, JSON round-trip, error evidence and cleanup.
- `output/tests/vera-compat/afb9a6c83dc84bf9a11f8ac934ad4064/`: raw guest reports and reference JSON.

The guest reports confirm the existing emulator's mask 02 and absence of an
extended version page; they do not silently label it 48.156.1. Further model changes
will use those observations with identified source references and independent
fixtures. Run the full suite once the overall emulator work is complete,
following the user's targeted-test policy.

## Installed-target acceptance, 2026-12-23

The user installed the 3262-byte 6502 app. Its on-card CRC32 is `2A9F9EA6`,
matching the staged file. Two observations on COM3 matched after normalization;
both report complete register restoration and the following DIR passed.
The second report's CRC32 is `1625FAD9`. Raw serial and comparison data are
`output/vera-compat-6502.json.serial.txt` and `output/vera-compat-6502.json`.
The standalone observation and capture metadata are retained under
`emulator/tests/vera/installed-48.156.1.{txt,json}` for offline regression.

Observed extended DCSEL mask is `7E`; page 63 returns `56 30 9C 01`.
Page 2 reads `00 30 9C 01` and page 5 `56 30 00 00`, consistent with the
public R48 register-bank layout, with the installed minor version differing.
Both address-high registers expose every bit, including flags 02/04 that the
older emulator masks away. All controlled byte increments match the old
emulator's byte-step behavior; nibble/FX behavior remains a separate model task.
SPI readback is `00,02,04,06,00,00,00,06` for requests
`00,02,04,06,10,20,30,36`: slow is 02, Auto-TX is 04, and the guest driver's
10/20 flags are ignored by the module. This establishes the mask discrepancy
on actual hardware; guest-driver changes still need explicit/Auto-TX SD checks.

The current rev4 reference differs at 309 bank bytes and six address-flag
observations. No SPI/increment mismatch was observed. These are observations
of this image, not an identification of its original HDL or full FX timing.
The next software batch implements the observed extended register contract
and independently checks further R48 behavior before hardware acceptance.

## Provenance

This observer and its parser/tests are independently written project code.
They reuse the existing app transport, SDK, CRC nibble primitive, PC bytewise
CRC, paced serial helper, emulator core and host harness builder. No vendor
implementation or firmware is imported into the shipped probe/emulator.
Behavioral references are Joe Burks/Frank van den Hoef's MIT-licensed
[top.v at 9e05b13](https://github.com/jburks/vera-module/blob/9e05b13db19a6ffa143d12c4458c8ce7c531bfeb/fpga/source/top.v)
and address-port definition in the same revision, plus the project's pinned
rev4 reference and observed installed version bytes. The differing public
release is [X16Community v48.0.1](https://github.com/X16Community/vera-module/releases/tag/v48.0.1).
It was downloaded only into the ignored research directory for comparison.
The source branch review remains in [VERA_SPI_REVIEW](VERA_SPI_REVIEW.md).
