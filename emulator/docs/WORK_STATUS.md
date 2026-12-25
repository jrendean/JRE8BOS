# Emulator acceptance and maintenance

## Accepted for current use, 2026-12-23

The user accepts the emulator as good enough for current 6502/Z80 development
and existing VGA workloads and directs that emulator work be marked done for
now. This closes the active completion phase. The known Z80 VERA FX-read
limitation remains represented by its measured board profile; its electrical
cause does not need to be resolved to accept this phase.

Composite/interlace support, exact original FPGA source identity, tighter
physical timing and electrical/analog verification remain documented limits,
not active completion blockers. Existing validation evidence remains valid;
this status change modifies no code and requires no repeated tests or board
action. Other project work is ordered in [NEXT_WORK](../../docs/NEXT_WORK.md).

New hardware, CPUs, system/platform changes or firmware protocols must include
corresponding emulator profiles/models/state/acceptance coverage or an explicit
linked follow-up. Reopen maintenance for a concrete regression, changed hardware
behavior or a selected feature that needs a presently unsupported capability.
Earlier resumed/pending wording below is historical progress, superseded by
this acceptance where it concerns completing the current phase.

Resumed by user instruction, 2026-12-11, after the provenance/maintenance commit
`ceb3095`. Scope is the existing 6502 and Z80 systems; new processors/platforms
remain excluded. The earlier pause is superseded for this work. Keep one C core,
real guest boot/I/O, polling-only shipped profiles and independent test oracles.

## Hardware identity supplied by the user

- Both CPU boards run at 10 MHz; Z80 marking is **Z84C0010PEG**.
- LCD is **LCM2004E**, 20x4, standard HD44780-compatible. The actual character
  ROM and measured oscillator/power characteristics remain unidentified.
- The physical 6502 board has no RTC connected and no audio amplifier. Its
  `DATE: RTC not found` response is expected, and amplified audio cannot be
  checked on that board. The physical Z80 read its RTC successfully.
- Previously reported VERA bytes are **56 30 9C 01** (48/156/1). Retain that
  observation; no repeat version request is required to acknowledge it. These
  bytes alone do not identify the flashed bitstream or resolve the SPI-bit gap.

## Installed VERA target follow-up, 2026-12-23

The installed 6502 image is now identified by two independent matching full
2 MiB flash captures: SHA-256
`9AF2DFC437A68E3EFAA1DC71A1EAE8302D00401C353D8FAB2C9AE855E891275F`,
CRC32 `6788F51F`. Its header says **VERA R48.156.1**, iCE40UP5K-SG48,
June 15, 2025. [Capture evidence](../../docs/hardware/VERA_FLASH_BACKUP.md).
The user directs us to assume the Z80 has the same complete firmware; its
independently captured first 4 KiB match. This is an explicit working assumption,
not an independently verified full Z80 image. Another Z80 dump is not required.

This identifies a binary target, not its original Verilog revision. All 32
public jburks branch tips were reviewed. The public X16Community v48.0.1
release asset additionally has SHA-256
`614F729A5E20454A6ADF1E58B9047C9ADE058DD2E2FF3F19C6654D999D36763A`,
a January 6, 2025 header and different version text; it is not the captured
image. Seven historical FPGA binaries in the jburks branch trees date from
2019/2020 and also do not identify this build. Research files stay ignored under
`output/experiments/vera-identity/`; no downloaded firmware is redistributed.

At the start of this follow-up the emulator implemented the older pinned rev4 contract. In particular,
it masks CTRL to two bits and has no banked version/FX implementation, whereas
the newer public R48 source has six DCSEL bits and banked registers. Changing
only the version bytes would hide missing behavior. The next prerequisite is
a bounded register/address/SPI compatibility probe on the installed target,
compared with the same probe against the emulator. Physical electrical timing
remains pending as previously agreed. No speed investigation is required.

The [VERACOMP observer](../../docs/hardware/VERA_COMPATIBILITY.md) is now built
and staged for both CPUs. The shared C observer passes the production rev4
fixture and an independent synthetic banked fixture, including active-FX skip,
address wrapping, register restoration and no-write failure guards. Both actual
guest COMs pass two cached launches followed by DIR with unchanged base images.
The strict PC parser/capture checks pass using those real guest reports; only
the external serial object is replaced for PC entry tests. Logs and precise
scope are retained in the observer guide. No production VERA behavior or
snapshot contract is changed by this diagnostic batch.

The 6502 hardware observation now passes: installed file CRC32 `2A9F9EA6`,
two matching observations, register restoration and subsequent DIR. Its report
CRC32 is `1625FAD9`; retained evidence is
`tests/vera/installed-48.156.1.{txt,json}` and the observer guide above.
Observed DCSEL mask is 7E, address-high flags include 02/04, version is
48.156.1, and SPI slow/Auto-TX are 02/04. Guest 10/20 flags are ignored.
The older emulator differs in bank/flag behavior, not ordinary byte increments
or SPI masks. Installed-target compatibility implementation can now proceed;
another full dump, speed test or timing instrument is not needed.

The shared guest SPI-mask correction now uses slow 02 / Auto-TX 04. Focused
driver/card and timeout fixtures pass. Both CPU guests boot the new staged
STAGE0/SYSTEM through their pre-change ROMs, run cached observations twice and
complete DIR without changing base images. The bridge additionally checks
Auto-TX payload reads and overlay write/read; SDSC established framing is
separate from the existing SDv2/CCS initialization restriction. No CPU/VERA
workaround or new assembly is introduced. Physical boot of the staged guest
updates remains pending; continue independent installed-target model work
before the next hardware handoff. [Resolution and logs](../../docs/hardware/VERA_SPI_REVIEW.md#installed-mask-resolution-2026-12-23).

The standalone R48 address/FX engine now matches 3653 independent RTL clocks,
all 45 recorded state/memory outputs and 215 active serialization continuations
under MSVC/GCC. It includes nibble/cache/transparency, line/polygon/affine modes
and signed multiply/accumulate. [Source pin, fixture and limits](FX_RTL.md).
Runtime/profile/audio/graphics integration and complete-machine snapshot
migration now pass the focused MSVC checks. All 154 controlled physical
observation rows match the running R48 profile; both CPUs pass 64 active
FX/graphics/audio snapshot continuations. The independent R48 audio and
graphics traces pass MSVC/GCC, preserving the older fixtures. Snapshot format
10 retains the profile and pending pipeline; old formats restore rev4.
[Coverage and remaining boundaries](R48_PROFILE.md). Frontend selection and
real guest acceptance now pass: CLI and desktop default to R48.156.1, with
explicit rev4 selection and per-CPU desktop persistence. Both actual VERACOMP
guests run twice and match the installed hardware observations, then complete
DIR. Both full VERA/PSG/GAME runs pass with identical initial GAME frames;
both desktop packet-input smoke checks pass. CLI continuation, archived
formats 1-5, overlay/replay and profile restoration pass under GCC. Runtime,
FX, snapshots and bus checks also pass GCC. No physical FX claim is added.

Evidence: `output/logs/emulator-r48-{guests,apps,desktop,settings}.log`,
`emulator-r48-cli-gcc-tests.log`, `emulator-r48-runtime-gcc-tests.log`;
actual app artifacts `output/emulator/vera-apps/a255943eb4124e6b9209958c9241eccc/`
and desktop artifacts `output/emulator/desktop-smoke/9b726dacff02443d872112d27335f733/`.
These are targeted gates; the final full suite remains deferred until all
planned software edits are complete, as the user requested.

Frontend RTC defaults now match the supplied topology: absent on 6502,
present on Z80. CLI `--rtc` and the desktop connection checkbox override
that per board. The existing RTC power state represents the disconnected
endpoint and already persists in snapshots; no wire-format change is needed.
Targeted settings and GCC CLI defaults/override/snapshot checks pass.

The normal VERAFX workload and strict CRC-first PC capture are now validated
using both actual guests, repeated cached launches, all 29 result bytes,
patterned scratch restoration, subsequent DIR and unchanged base images.
The PC entry replays those real reports through an external-I/O fixture;
malformed/changed results, wrong on-card CRC and port cleanup are checked.
Both CPU-specific apps are staged in `output/sd/<cpu>/DIAG/VERAFX.COM`.
[Physical handoff, file CRCs and exact scope](../../docs/hardware/VERA_FX_COMPATIBILITY.md).
New cards are needed for that physical workload and the staged SDK SPI-mask
boot check; no flash dump, new ROM or JP1 operation is needed.

## Installed-board acceptance follow-up, 2026-12-23

Both cards have now been updated. Five on-card CRC32 identities per board
match the staged STAGE0, SYSTEM, SD, VERACOMP and DEBUG files. SD reads work;
6502 reports the expected absent RTC and Z80 responds to its RTC. Results
are retained in `tests/vera/installed-sdk-files.json`. No file hexdumps were
used. The boards remain usable at their root prompts with JP1 open.

The 6502 FX workload matches twice. The Z80 observation exposed missing FX
read events: DATA address increments, cache filling and accumulator commands
do not fire, while ordinary returned values and the tested write paths work.
VERAFX2 now explicitly addresses every scratch save/verification byte and
reports read-step capability separately; its normal apps are staged and pass
both real guests. An emulator-tested 1812-byte C RAM variant, sent through the
existing CRC-verified DEBUG Intel HEX loader, confirms two matching physical
Z80 observations with complete scratch restoration and subsequent DIR. No
new assembly, SD write, ROM update or additional card update is required.

The named `r48.156.1-z80` mode reproduces those measured FX events and is the
default for new Z80 frontend sessions. Both 154-row physical observations now
match their running profiles; all three modes retain snapshot continuity.
The independent R48/reference and legacy rev4 modes remain selectable. The
electrical cause and unmeasured SPI Auto-TX read events are not inferred.
[Measurements, fixtures and precise boundaries](Z80_VERA_READS.md).

Targeted native runtime/settings, GCC CLI profile/state, both actual VERACOMP
and both VERAFX2 guest/PC checks pass. Both full installed-profile VERA/PSG/GAME
runs pass with identical GAME frames. Logs: `emulator-z80-reads-*`,
`emulator-installed-board-guests.log`, `verafx2-board-guests.log`,
`verafx2-ram-physical.log`, `verafx2-ram-verified.log`, `emulator-installed-apps.log` under `output/logs/`.
Final complete suites/package verification are repeated after this newly
measured board-mode change; unchanged CPU corpora/RTL traces are reused.

## Final installed-profile verification, 2026-12-23

The committed runtime at `5f4d665` passes the complete final suites:
MSVC **29/29**, GCC **31/31**, Clang **31/31**. Both installed-profile
VERA/PSG/GAME runs pass with identical GAME frames. Both extracted desktop
profiles pass SD boot, serial DIR, adapter keyboard DIR and nonuniform VGA
presentation. The extracted static-runtime package passes payload/notices,
both-CPU CLI continuation, overlay and input-file protection checks.

The actual Actions package entry, invoked through a fresh PowerShell script
file with the workflow's exit-code propagation, exits **0**. The earlier
expected-rejection exit-code leak is fixed. A local wrapper quoting mistake
was corrected before accepting that process-exit proof; it did not change
the runtime or passing test results. GitHub confirmation awaits a push;
these commits have not been pushed.

Current evidence is `output/logs/emulator-final-actions-entry.log`,
`emulator-r48-final-{gcc,clang}-tests.log` and
`output/emulator/desktop-smoke/ceaa5b612a0745e99426f03614773da6/`.
The ZIP is `output/emulator/packages/jre8emu-0.1.0-windows-x64.zip`; its
refreshed `verification.json` sidecar records the clean runtime revision,
current archive checksum, validations, reused evidence and remaining limits.
No full checks are repeated for this documentation-only acceptance record.

No further SD update or board action is needed for this completed VGA-profile
batch. VERAFX2 is staged for a future normal-app update; the serial RAM check
already covers the Z80 follow-up. Composite/RGB15k/interlace presentation,
exact original FPGA source identity and electrical/analog verification remain
outside the accepted software contract. The Z80 FX-read electrical cause and
physical SPI Auto-TX read-event behavior remain explicitly unverified.

The [VERACOMP observer](../../docs/hardware/VERA_COMPATIBILITY.md) is now built
and staged for both CPUs. The shared C observer passes the production rev4
fixture and an independent synthetic banked fixture, including active-FX skip,
address wrapping, register restoration and no-write failure guards. Both actual
guest COMs pass two cached launches followed by DIR with unchanged base images.
The strict PC parser/capture checks pass using those real guest reports; only
the external serial object is replaced for PC entry tests. Logs and precise
scope are retained in the observer guide. No production VERA behavior or
snapshot contract is changed by this diagnostic batch.

Next required hardware action is to copy the CPU-specific
`output/sd/<cpu>/DIAG/VERACOMP.COM` onto one board's card, leave JP1 open and
return to its shell. The PC script can then collect the short observation
over serial. This is the prerequisite for installed-firmware compatibility
changes; another full dump, speed test or timing instrument is not needed.

## Installed VERA target follow-up, 2026-12-23

The installed 6502 image is now identified by two independent matching full
2 MiB flash captures: SHA-256
`9AF2DFC437A68E3EFAA1DC71A1EAE8302D00401C353D8FAB2C9AE855E891275F`,
CRC32 `6788F51F`. Its header says **VERA R48.156.1**, iCE40UP5K-SG48,
June 15, 2025. [Capture evidence](../../docs/hardware/VERA_FLASH_BACKUP.md).
The user directs us to assume the Z80 has the same complete firmware; its
independently captured first 4 KiB match. This is an explicit working assumption,
not an independently verified full Z80 image. Another Z80 dump is not required.

This identifies a binary target, not its original Verilog revision. All 32
public jburks branch tips were reviewed. The public X16Community v48.0.1
release asset additionally has SHA-256
`614F729A5E20454A6ADF1E58B9047C9ADE058DD2E2FF3F19C6654D999D36763A`,
a January 6, 2025 header and different version text; it is not the captured
image. Seven historical FPGA binaries in the jburks branch trees date from
2019/2020 and also do not identify this build. Research files stay ignored under
`output/experiments/vera-identity/`; no downloaded firmware is redistributed.

The emulator still implements the older pinned rev4 contract. In particular,
it masks CTRL to two bits and has no banked version/FX implementation, whereas
the newer public R48 source has six DCSEL bits and banked registers. Changing
only the version bytes would hide missing behavior. The next prerequisite is
a bounded register/address/SPI compatibility probe on the installed target,
compared with the same probe against the emulator. Physical electrical timing
remains pending as previously agreed. No speed investigation is required.

## Accepted batch, 2026-12-22

| Area | Current work / acceptance boundary |
| --- | --- |
| LCD | Shift/address/read and 5x10 custom-character changes pass bus/presentation fixtures. Physical CGROM/timing remain separate. |
| RTC | Register masks, coherent reads, alarms/MFP, trimming and explicit power domains pass functional fixtures; state persists in snapshots. |
| SD | Persistent overlays with base identity/checksum and atomic save, retained writes on failed load, CMD18/CMD12, SDSC addressing/CSD, write protection and power-loss fixtures pass. Small SDHC images remain synthetic. |
| CPU/board | [Bounded conformance](CPU_CONFORMANCE.md) passes 6,137,301 independent vectors. [External fixtures](VECTOR_TESTS.md) pass all 2,540,000 supplied WDC cases, including bus traces. All 1,604,000 supplied Z80 cases pass. Twelve physical cases on each CPU match; reset/interrupt/electrical timing gaps remain open. |
| VERA | Clocked rev4 layer/sprite arbitration, double buffering, composition and audio pipelines have independent RTL comparisons. Retained DATA prefetch/delayed writes are implemented. Other output modes/FX and installed firmware compatibility remain under review; do not change guest SPI constants based on assumptions. |
| Input | [Per-CPU keyboard/XInput bindings](INPUT_BINDINGS.md) are implemented and tested. Actual firmware runs optionally in both frontends; pin and guest fixtures pass. Broader MCU/electrical/physical controller validation remains open. |
| Desktop | Correct settings cache-flush return handling; dynamic directory-count smoke checks; storage/state/recording menus and audio reconnect implemented. Both profile smoke fixtures pass. Terminal controls/scrollback are accepted below; physical audio/controller and device-recovery validation remain open. |
| Debug/replay | Side-effect-free inspection, break/watch/step scripts, versioned CPU/device/SD/host-input snapshots and deterministic virtual-tick input replay pass both-CPU fixtures. Built-in scheduler only; terminal/settings/speaker queue excluded. |
| Delivery | Windows x64 ZIP, static runtime, retained notices, extracted-runtime tests and Linux GCC/Clang plus Windows CI are implemented; see [DELIVERY](DELIVERY.md). Hosted workflow execution awaits a push. |

The initial stale settings object/link failure and cache-flush test failure are
resolved. Both the isolated build at `output/experiments/emulator-resume/build`
and normal `output/emulator/msvc` build pass 13/13 native CTest cases.
The resumed review also blocks unrecorded SD-save state changes while recording,
retains recording after save failure for retry, prompts for snapshot-restored
SD changes, and prevents CLI sidecars from replacing input files/captures.

Reproduce from the repository root:

```powershell
./emulator/build.ps1 -Test
./emulator/tests/smoke_state.ps1
./emulator/tests/smoke_boot.ps1 -Machine all
./emulator/tests/smoke_desktop.ps1 -Machine all
./scripts/validation/verify_provenance.ps1
```

Evidence under `output/logs/emulator-resume/`:

- `resume-default-build.log`: native build and 13 CTest cases.
- `resume-gcc.log`: Ubuntu/WSL GCC direct build and all nine portable unit
  executables. WSL CMake is unavailable; source lists are taken from the native
  compilation database by `output/experiments/emulator-resume/gcc-check.sh`.
- `resume-state-final.log`: both-CPU CLI snapshot continuation, overlay reopening,
  debugger and input-file protection; artifacts under
  `output/tests/emulator-state/3fe88b05c570465e88396bd73a0e6ebc/`.
- `resume-cross-host.log`: byte-identical native Windows and Ubuntu/GCC
  snapshot files on both CPUs using the state fixture above.
- `resume-provenance.log`: retained payload/notice integrity checks pass.
- `resume-boot.log`: unchanged ROM/STAGE0/SYSTEM shell, DIR, DATE and BANK VERIFY
  on both CPUs, deterministic images and preserved base hashes; artifacts under
  `output/emulator/smoke/e25bc7e9cc404d36b19c23c4021383c4/`.
- `resume-desktop-final.log`: both-CPU window/boot/serial/adapter/profile-switch
  acceptance; artifacts under
  `output/emulator/desktop-smoke/c3a10026812a4ce186e876a817316e59/`.

No guest source or binaries were changed. CPU/board conformance, installed VERA
compatibility, actual AVR/PS2 execution, configurable host bindings, physical
timing/captures remain separate
backlog items. These do not reopen the accepted functional batch above.

Behavioral specifications and local consumer attribution live in
[DEVICE_REFERENCES](DEVICE_REFERENCES.md). Update [ACCURACY](ACCURACY.md) only
with scoped evidence; software fixtures cannot establish physical timing.

## Delivery acceptance, 2026-12-22

`./emulator/package.ps1 -GuestSmoke` builds/tests the static-runtime binaries,
creates the ZIP, checks its exact extracted contents and notices, verifies no
external MSVC runtime imports and runs both-CPU CLI and desktop guest acceptance.
The archive is `output/emulator/packages/jre8emu-0.1.0-windows-x64.zip`;
`build-info.txt` identifies its source/configuration. Python is optional for
ordinary native builds and required by the portable CI CLI gate.

Local evidence: `output/logs/emulator-delivery/package-final.log` and
`package-desktop.log`; GCC and Clang CMake/CTest logs are `gcc.log` and
`clang.log` in the same folder. Each portable build passed 13 tests, including
independently encoded overlay/replay CLI fixtures. The Windows package passed
13 native tests and extracted-runtime acceptance. GitHub Actions is configured
but has not been run remotely; no package has been published.

## Arithmetic acceptance, 2026-12-22

[CPU_CONFORMANCE](CPU_CONFORMANCE.md) records 1,350,720 independently calculated
binary/valid-BCD and Z80 byte/flag vectors, executed through the public adapters.
Native MSVC passes 14 CTest cases. Linux GCC and Clang pass 14 each, including
portable CLI acceptance. Logs are under `output/logs/emulator-conformance/`.
No CPU/device implementation, timing, guest binaries or IRQ wiring changed.
The subsequent addressing/word/prefix/rotate batch below extends this baseline.
Full external instruction suites and physical bus/timing checks remain separate
gates.

## Addressing and word/prefix/rotate acceptance, 2026-12-22

[CPU_CONFORMANCE](CPU_CONFORMANCE.md) records 603,861 new vectors covering
65C02 LDA/STA boundaries, CMOS indirect jumps and shifts/rotates, plus Z80 word
arithmetic, accumulator/CB rotations and DD/FD indexed memory operations.
The shared flat-bus driver now handles controlled writes and a 256-tick guard;
all earlier arithmetic expectations remain independent and pass unchanged.
MSVC, GCC and Clang each pass 15 local CTest cases. Logs live under
`output/logs/emulator-modes/`. No production CPU/device/guest behavior changed.
Next: relative branches, stack/control flow and bit operations. Full instruction
vectors, installed-variant details and physical timing remain separate gaps.

## Branch/stack/control/bit acceptance, 2026-12-22

[CPU_CONFORMANCE](CPU_CONFORMANCE.md) records 4,182,720 additional independent
cases, bringing the bounded total to 6,137,301. Native MSVC and Linux GCC/Clang
pass 16 tests each; evidence is under `output/logs/emulator-finish/control-*`.
No production CPU behavior changed. Physical verification remains pending by
explicit user direction; no new captures are available.

The user authorized completing the remaining existing-system software work,
with a commit after each validated batch. Ordered work is in
[NEXT_WORK](../../docs/NEXT_WORK.md#emulator-phase-closed).

## Serial terminal acceptance, 2026-12-22

The [portable terminal model](TERMINAL.md) adds bounded 512-line scrollback,
deferred wrap, cursor/erase/edit controls, margins and common 16-color SGR
attributes. The Windows serial view uses it and provides wheel/Shift navigation.
Native MSVC and Linux GCC/Clang pass 17 tests; both guest desktop profiles pass.
Evidence lives under `output/logs/emulator-finish/terminal-*`. Hardware/replay
state is unchanged; terminal contents remain host-only presentation.

## Input binding acceptance, 2026-12-22

[INPUT_BINDINGS](INPUT_BINDINGS.md) records per-CPU keyboard/XInput maps,
unassigned/default recovery, validation, held-input cleanup and persistence.
All 18 local MSVC/GCC/Clang tests and both-guest desktop profiles pass; evidence
is under `output/logs/emulator-finish/bindings-*`. The guest protocol remains
unchanged. Next is functional LCD/RTC/SD protocol and failure-case review.

## Device protocol review acceptance, 2026-12-22

RTC MFP now follows the running/trimmed divider with the documented direct
oscillator bypass. SD multi-read CMD12 collection preserves simultaneous data
output. Tests cover restart/trim phase, CMD12 full duplex, command/payload CRC
failure and retry, and LCD busy/read boundaries. All 18 local MSVC/GCC/Clang
tests and both guests' shell/DIR/DATE/BANK checks pass. Evidence is under
`output/logs/emulator-finish/device-*`. No CPU clock or shipped IRQ routing
changed. Physical oscillator timing, full SD command/state coverage and other
accuracy gaps remain explicit; this accepts the bounded profile review.

## Replay/reproducibility acceptance, 2026-12-22

Headless `--digest-out` emits a new-file-only manifest containing configure-time
source identity, input identities, final state/RGB8 frame and additional-run
raw stereo audio digests. Snapshot loading now preserves inspectable CPU bus
faults without permitting execution to resume. Replay fixtures cover all input
event kinds and bounded input overflow. All 18 MSVC/GCC/Clang tests pass; both
native CLI profiles independently check manifest fields, hashes and overwrite
protection. Evidence: `output/logs/emulator-finish/replay-*`. The existing
built-in scheduler boundary remains; this does not establish full CPU/device
fidelity or physical timing.

## External vector integration, 2026-12-22

[VECTOR_TESTS](VECTOR_TESTS.md) records pinned MIT corpora, exact offline CI
selection, seeding and comparison boundaries, and full-corpus results. All
2,540,000 supplied WDC cases pass; Z80 has 1,595,108 passes and 8,892 remaining
SCF/CCF/repeating-block differences against its NMOS-derived oracle. No
production CPU changes are inferred from that mismatch alone. Native MSVC
passes 18 tests/builds the bridge; Linux GCC/Clang pass 20 tests including both
offline vector gates. Full external runs use GCC. Evidence lives under
`output/logs/emulator-finish/vectors-*`. This accepts the integration and WDC
supplied-corpus result, not full Z80 or interrupt/reset/physical conformance.

The [ATtiny861A fixture](ADAPTER_FIRMWARE.md) runs a fresh firmware image on
simavr and checks keyboard make/break, parity recovery, SNES press/release and
host transfers through logical pins. The desktop uses the packet adapter.
The fixture also verifies standard and wheel mouse negotiation and motion.
Runtime firmware integration and physical timing remain pending.

The VERA sprite renderer applies the pinned rev4 798-clock line cutoff to
presentation and collisions. Its deterministic bus model includes the
registered acknowledgement and renderer latch for each uncontended word.
A saturated line fixture checks the
last writable pixel and that clipped sprites consume time. Shared VRAM
arbitration and exact installed bitstream behavior remain open.

SD register acceptance covers power-up OCR reporting, readiness of register
data reads, ACMD51 data/CRC and the CMD13 versus ACMD13 distinction. Native
MSVC and Linux GCC/Clang pass all registered tests. Logs are under
`output/logs/emulator-finish/sd-register-*` and `final-clang.log`.

The Windows x64 ZIP passes extracted payload and notice checks, static runtime
checks, both CLI profiles, and both desktop guests. Native boot smoke checks
also pass shell, DIR, DATE and BANK VERIFY with preserved base images. Logs
are `output/logs/emulator-finish/final-package.log` and `final-boot.log`.

## Physical serial comparison, 2026-12-22

Both running shells passed directory listing and `BANK VERIFY` for banks
08–1F. The Z80 returned its RTC time and the unpopulated 6502 RTC was absent
as expected. At the configured 10 MHz and 32 SIEVE passes, both physical boards
matched all four result lines from packaged emulator revision `815625f`.
The 6502 reported 514 C frames and 159 assembly frames per run. The Z80
reported 329 C frames and 228 assembly frames per run. Both reported 1028
primes in every run. The installed SIEVE files were read over serial and their
SHA-256 digests matched the staged files used in the emulator. Boot from reset
on the physical boards and electrical timing remain pending. Recordings and
emulator ROM/SD manifests are under `output/logs/emulator-physical/`.

After copying the current utility to both cards, `CRC32` confirmed that
the four selected installed files match the staged copies. The host calculated
the reference values with Python `zlib.crc32`; the boards returned one line
per file over serial. No file contents were dumped in this check.

| File | Physical 6502 / staged | Physical Z80 / staged |
| --- | --- | --- |
| `UTILS/CRC32.COM` | `FB4715B0` | `27BACD4D` |
| `DIAG/SIEVE.COM` | `C22B1CCD` | `732E2638` |
| `STAGE0.BIN` | `AC968DDE` | `D89DECF7` |
| `SYSTEM.BIN` | `E21F6974` | `0D7C030D` |

Console logs are in `output/logs/emulator-physical/20261222-crc32/`.

The Z80 core now exposes the flags generated during repeating block
instructions. The full pinned corpus reports 1,601,790 passes and 2,210
remaining SCF/CCF discrepancies. All eight repeating block families pass.
The external suite remains an NMOS-derived comparison. See
[VECTOR_TESTS](VECTOR_TESTS.md) for the coverage and pending CMOS questions.

ACMD22 now returns successful blocks from the last SD write, preserving the
count after a rejected payload. Snapshots with a nonzero count use format 2.
Format-1 loading remains supported and is tested alongside format-2 round trips.
The pinned rev4 VERA register model also returns zero for audio FIFO reads and
masks reserved high scroll bits. Evidence is under
`output/logs/emulator-finish/sd-count-*` and `vera-read-*`.

## Z80 flag-history acceptance, 2026-12-22

The core now tracks flag-writing instructions separately from flag values,
clears history for DD/FD prefixes and preserves F's X/Y bits in SCF/CCF when
required. The production adapter matches all twelve cases captured from the
installed Z84C0010PEG over serial. All 1,604,000 pinned external Z80 cases pass;
94 selected cases remain in offline CI. This is not electrical bus validation.
See [vector evidence and physical procedure](VECTOR_TESTS.md).

Z80 snapshots use format 3 for both history fields. Tests resume at each of 100
successive T-states and check identical complete continuation digests. Loading
format 1 is also tested using its independent wire layout; older snapshots
start with cleared history. Native MSVC and Linux GCC/Clang suites pass.
Logs are under `output/logs/emulator-finish/z80-q-final-*` and
`vectors-z80-q-final.log`. The physical diagnostic changes RAM only; no SD
update was needed. Runtime AVR integration, VERA arbitration/composition/FX
and audio pipeline fidelity remain open.

SD erase acceptance, 2026-12-22: CMD32/CMD33/CMD38 now erase an inclusive
range into the overlay, matching the advertised zero erased-data value.
Allocation completes before any existing sectors change. Fixtures cover
sequence/range failures, cancellation, status inspection, chip-select changes,
SDSC addressing, write protection, busy and unchanged base-image bytes.
Format 4 stores pending ranges and status; older formats remain loadable.
Both CPU snapshot fixtures and native MSVC/Linux GCC/Clang suites pass.
Logs: `output/logs/emulator-finish/sd-erase-*`. These temporary-image tests do
not erase or update physical SD cards. Busy timing remains nominal.

PCM FIFO boundary acceptance, 2026-12-22: a pinned-RTL fixture found that an
exactly exhausted FIFO cancels the sample before DONE. The C model now
matches all 36 mono/stereo, 8/16-bit boundary cases, with the same matrix in
offline CTest. [Fixture and reproduction](AUDIO_RTL.md). MSVC and Linux
GCC/Clang pass all registered tests. Frame-level output latency and writes
during a fetch remain open; no physical sound equivalence is claimed.

The guest VERA acceptance fixture now queues twelve mouse packets, exceeding
GAME's eight-event frame budget. It checks intermediate progress with remaining
packets, cumulative displacement, wheel, key release/input loss and text restore.
The previous four-packet assertion assumed one packet per frame and failed
against the current staged guest, which correctly combined all four. Both
6502 and Z80 full guest runs now pass, including identical initial GAME frames
and unchanged base SD images. Logs: `output/logs/emulator-finish/guest-burst-*`.

Twelve physical W65C02S decimal ADC/SBC cases now match the production adapter,
including N/V/D/Z/C and both carry inputs. Those observed expectations are
retained in the public-adapter arithmetic fixture; MSVC and Linux GCC/Clang
pass. [Physical procedure and limits](CPU_CONFORMANCE.md#physical-decimal-arithmetic-comparison-2026-12-22).
No SD update was needed, and both boards returned to their shell prompts.

The native ATtiny861A execution core passes the same firmware pin fixture as
simavr, using both standard and wheel-enabled images. All 1,572,864 independent
arithmetic cases and control/GPIO/error tests pass under MSVC, GCC and Clang.
Logs: `output/logs/emulator-finish/avr-core-final-*`. The packet model remains
the runtime input backend until the scheduling/integration batch below.

The optional ATtiny firmware backend now runs in both CLI and desktop sessions.
Automatic digital PS/2 negotiation, raw keyboard/modifiers, mouse/wheel, four
SNES ports and the PPI host transfer execute through firmware instructions.
Both standard and wheel firmware tests pass. Format-5 snapshots retain all
MCU/wire state and require matching flash identity; pending startup transfers
resume identically on both host CPUs. Both real desktop guests pass SD boot,
UART and firmware keyboard DIR, reset/switch and unchanged-image checks.
MSVC passes 20 CTests and Linux GCC/Clang 22. See
[backend contract and evidence](ADAPTER_FIRMWARE.md#runtime-firmware-backend).
Runtime AVR integration is complete for the supplied firmware; broader MCU
peripherals and electrical measurements remain outside this digital tier.

## Audio pipeline acceptance, 2026-12-23

The pinned rev4 audio model now advances PSG/PCM/BRAM/FIFO stages at 25 MHz,
including writes/reset, exact-tail cancellation, noise sampling, DAC latency
and signed quantization. All 4096 independently generated RTL clocks match.
Both CPUs resume 100 snapshots across active audio work with identical complete
continuations. Archived snapshot formats 1-5 migrate and resume in new format 6.
Native MSVC passes 21 CTests and Linux GCC/Clang 23; both real VERA/PSG/GAME
runs and the optional AVR backend pass. [Contract, reference and evidence](AUDIO_RTL.md).
No physical speaker/analog or installed-bitstream accuracy claim is added.

The clocked layer/sprite engines and shared VRAM arbiter now match 12,800
independent RTL clocks and complete final line buffers across sixteen cases.
MSVC passes 22 CTests; GCC and Clang pass 24 each. Runtime buffer/composer
integration remains open. [Evidence and reproduction](GRAPHICS_RTL.md).

The live device now runs the tested graphics engines at 25 MHz, with shared
CPU/layer/sprite VRAM priority, physical line-buffer aliasing/swaps, registered
composition/scaling/palette output and sprite erasure. A separate pinned-RTL
fixture matches 9,600 composer/buffer/VGA clocks. Sprite collision IRQ now
reaches status one clock after the renderer's frame capture; DC_VIDEO exposes
the read-only field bit. Host presentation reads emitted pixels without changing
state. Format 7 retains all buffers and pending graphics work; native format-6
migration and archived formats 1-5 are checked. Both CPUs resume 100 successive
snapshots across active graphics and audio work with identical continuations.
MSVC passes 23 CTests; GCC and Clang pass 25 each. Evidence is under
`output/logs/emulator-finish/graphics-runtime-*`. Physical timing and installed
bitstream identity remain pending.

Both real guest VERA/PSG/GAME suites pass with identical initial GAME frames and
unchanged base SD images. Artifacts:
`output/emulator/vera-apps/a6331e40b3e642a5996d84e5e7d59c7c/`.

DATA-port timing acceptance: each port now retains its prefetched byte, writes
land on the IB edge and address/DATA accesses schedule the subsequent fetch.
Audio and graphics advance in chronological FPGA order. Cross-port stale cache,
delayed palette masking and 100 active pending-write snapshots on each CPU pass.
Format 8 adds the CPU-bus pipeline; formats 1-7 remain loadable. MSVC passes 23
CTests, GCC/Clang 25 each. Logs: `output/logs/emulator-finish/vera-prefetch-*`.
The API-to-FPGA phase is deterministic; physical CDC timing is unmeasured.

Both guest VERA/PSG/GAME suites also pass after prefetch integration, with
identical GAME frames and unchanged base images. Artifacts:
`output/emulator/vera-apps/31a0618cae084730b016bbbcdf2e99eb/`.

The final bounded SD command review adds CMD27 CSD programming with immutable
and one-way fields, temporary/permanent write protection, interrupted-transfer
and CRC rejection fixtures. CSD write length, erase flags and SDSC class bits
are corrected; unsupported lock class is no longer advertised. Forty unsupported
indices return illegal-command without side effects. Format 9 preserves card
registers and partial CSD programming; formats 1-8 remain loadable. Both CPUs
round-trip partial register transactions. All MSVC/GCC/Clang checks pass after
the targeted SDSC correction. Logs: `output/logs/emulator-finish/sd-csd-*`.
[Command matrix and limits](DEVICE_REFERENCES.md#spi-command-completion-review-2026-12-23).

Final sanitizer review: graphics/composer RTL fixtures, device protocols and
snapshot continuation pass AddressSanitizer/UndefinedBehaviorSanitizer with leak
checking. The debug build exposed an AVR shift-expression signedness warning;
explicit unsigned operands resolve it without changing results. All 1,572,864
AVR arithmetic cases pass under native MSVC, GCC, Clang and sanitizers, and
the actual firmware runtime passes. Logs: `output/logs/emulator-finish/wrapup-*`.

The final bus audit also selects the queued IB address for VRAM grants, rather
than CTRL.ADDRSEL's current pointer. DATA1 and a write crossing a word boundary
now check the registered RAM word as well as the returned byte. Native MSVC,
GCC and Clang pass the focused bus and independent graphics/composer fixtures.
Logs: `output/logs/emulator-finish/wrapup-bus-*`.

## Existing-profile software completion, 2026-12-23

The existing 6502/Z80 rev4 VGA software batches are complete within the accuracy
matrix's stated contract. Both full VERA/PSG/GAME runs pass with identical GAME
frames. Both CPUs also pass shell, DIR, DATE and BANK VERIFY, deterministic SD
image generation and unchanged base images:
`output/emulator/smoke/30f1082332a7488bba7ee9c2ba412800/`.
CLI snapshot/debug/overlay acceptance is under
`output/tests/emulator-state/ee37e541ce124dcc8a6413d5524b7f2f/`.

Both desktop profiles pass using the actual wheel-enabled ATtiny firmware
(`output/emulator/desktop-smoke/2c9c2048ac384b74a3b5b0f9b2d2e198/`), and
both extracted static-runtime executables pass packet-backend desktop checks
(`output/emulator/desktop-smoke/42491876eca5403d9b2eb5c423d20ad9/`).
The desktop harness now allows 180 seconds of host time for the same bounded
guest cycles and success assertions: the older 60-second limit timed out once
on Z80 while other CPU-heavy checks ran. The rerun passes both profiles.

The Windows archive is `output/emulator/packages/jre8emu-0.1.0-windows-x64.zip`;
its generated `verification.json` records source identity and archive checksum.
Final logs use `output/logs/emulator-finish/wrapup-*`. Native MSVC has 23 tests;
portable GCC/Clang have 25, including both offline instruction-vector gates.
No guest or SD staging files changed, so no card update is required.

Pending boundaries remain explicit: exact installed VERA bitstream/source
identity, board CDC/electrical/LCD/analog measurements and physical controller
checks. Composite/interlace and FX beyond the pinned rev4 VGA profile remain
unsupported; this completion does not claim those features or full silicon
equivalence. Previously supplied version bytes and missing 6502 RTC/amplifier
facts remain recorded above; no repeated capture or board action is requested.
