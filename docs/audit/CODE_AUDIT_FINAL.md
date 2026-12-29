# Repository audit closeout

Current-source provenance follow-up, 2026-12-24: the five initial exceptions
are closed through authorized sourced replacements/retirement and explicit
reference sourcing. [Closure evidence](PROVENANCE_CLOSURE_20261224.md) supersedes
the historical open-rights findings below without reconstructing import dates.

2026-12-05, baseline `21e2c7f`. **Source review and automatic validation complete;
physical acceptance passed by user report, 2026-12-06 (`807f773`).** The requested audit covers every
maintained area. This is a bounded review, not proof that every defect or possible
optimization has been found. Continuing review remains a development rule.

[Per-file coverage](CODE_AUDIT_COVERAGE.csv) records 596 identities at review time.
BASIC example paths follow the [current source layout](../../assets/basic/README.md).
The hashes describe the original review, including programs revised since then.
It covered 566 maintained source/build/test files, seven vendor/reference
records and 23 fitter/generated artifacts. There are no unclassified rows. Review levels are
explicit: implementation review, inherited bounded evidence, test-contract
review, vendor integration/provenance, or generated-artifact disposition. An
inventory match or passing test alone never upgrades a review disposition.

## Scope and decisions

| Area | Completed disposition |
| --- | --- |
| ROM, stage0, resident OS and console | Reviewed startup/reclamation ownership, loader/cache, ABI/vector callers, paths, handles, directory state, bank catalog and console addressing. Keep build-generated boot/handoff contracts and expert raw diagnostics explicit. Remove resident copies of stage0-only reclamation. |
| Drivers and FAT | Reviewed mount/read/cursors, all mutation/publication paths, optional link units, SD framing/error lifetime, RTC/I2C, LCD/UART and VERA interfaces. Fix confirmed malformed-image, append, timeout and clock-stretch defects; retain distinct read/write and transaction boundaries. |
| CPU backends | Reviewed both C/assembly integration surfaces and all four cc65 layouts. Repair existing Z80 BSS initialization; preserve measured kernels and physical bus differences. No new assembly optimizer or ABI introduced. |
| Apps and shared SDK | Reviewed every frontend plus media/input/graphics/frame/PSG/PCM/resource/settings/overlay/text helpers. Share COPY/MOVE implementation and exact-file path policy; retain thin CPU transports and app-specific policy. |
| BASIC and VI | Retain completed parser/input/ownership, text-gap and lifecycle reports. Inspect fixture contracts and shared writer consumers; no language redesign or repeat of the full release suite. |
| Native games, MODPLAY and SIEVE | Retain accepted model/mixer/transport/kernel optimization evidence. Fix BRICKRUN mutable DATA on cached entry. No audio kernel, playback rate or CPU instruction model changed. |
| ATtiny and programmable logic | Retain hardware-accepted adapter review/fixes. Review maintained decoder/MMU equations against address/bank contracts and record generated outputs separately. No firmware/fuse/pin/fitter changes in this batch. |
| Emulator | Review core/device/frontend integration and tests, repair raw input/loss/focus ordering and settings paths; retain one C core and pinned CPU implementations. Feature work remains paused. |
| Build, generators, examples and tests | Review compiler/output/map/fixture contracts, preserve independent oracles and generated provenance. Share numeric parsing and two fixture wrappers; remove redundant flag-sweep branch and unreachable guest test block. |
| Documentation and attribution | Regroup 51 guides/reports with their evidence, provide subject indexes and contributor navigation, preserve notices/known sources and record unresolved origins without invented licenses. |

[Technology decisions](CODE_AUDIT_TECHNOLOGY.md) retain portable guest C with
narrow measured kernels, AVR/PLD tooling and one C emulator core. Future C# UI,
bounded Rust components and Wasm use explicit prototype/measurement gates;
there is no unperformed benchmark or approved rewrite.

## Corrections and reuse

Findings A25-A47 in [the ledger](CODE_AUDIT_FINDINGS.md) cover this batch:

- FAT append follows/reuses retained tails through one allocation boundary path.
  Mount geometry and cluster links are checked against volume/FAT/addressability;
  corrupt directory walks are bounded, root terminators apply to all lookups,
  rejected MBR candidates restore the table, and FAT12 partitions are rejected.
- OS path normalization has one lexical implementation with separate drive,
  CWD and case policy. DIR and ATTRIB share an app-linked exact-file splitter;
  it preserves root intent before the OS normalizer strips root separators.
- SD timeouts remain failures through payload/CRC/deselect cleanup; timeout FF
  is not card-ready. Read/write initialization share bounded ACMD41 negotiation.
  I2C reads use the existing bounded clock-stretch wait.
- Z80 transient startup clears exactly N BSS bytes. Raw BANK reads publish after
  unmapping; mapped transfer buffers are rejected. BANK failure counts cannot
  wrap to PASS, failed ODUMP never reads uninitialized bytes, and exact-fit loads
  probe EOF without demanding another bank. Catalog registration checks capacity.
- The VERA cursor retains its high X byte beyond column 31. DATE checks decimal
  overflow before multiplication; DEBUG checks short HEX headers; I2C diagnostics
  retain read/restore failures. Five file frontends reuse existing drive checks.
- COPY/MOVE share one compile-time implementation, preserving file/overwrite and
  copy-then-delete cancellation boundaries. BRICKRUN restores entry-time DATA
  policy and pointer coordinates on cached launches.
- Host input emits raw make/CHAR-or-NAV/break, reports loss before held-state
  replay, and clears focus state even after dropped releases. Checked desktop
  path handling is shared by settings/dialog/CLI and preserves flush failures.

## Measurements and deployment

Fresh baseline and final artifacts use the same toolchain/flags. Baseline build
logs contain compiler warnings and an earlier PowerShell capture-status issue;
expected artifacts completed, both baseline memory gates passed and both ROM
hashes matched the accepted baseline. Final normal builds exit zero.

| Image (bytes) | 6502 before -> after | Z80 before -> after |
| --- | --- | --- |
| SYSTEM.BIN | 31767 -> 31349 (-418) | 26886 -> 26415 (-471) |
| STAGE0.BIN | 5538 -> 5565 | 4938 -> 4930 |
| DIR.COM | 2941 -> 3556 | 2209 -> 2687 |
| ATTRIB.COM | 15946 -> 16559 | 13995 -> 14296 |
| COPY.COM | 18179 -> 18519 | 16067 -> 16066 |
| MOVE.COM | 18213 -> 18558 | 16103 -> 16107 |
| BANK.COM | 12910 -> 12971 | 11058 -> 11239 |
| BRICKRUN.COM | 19843 -> 19869 | 18079 -> 18110 |
| MODPLAY.COM | 19399 -> 19399 | 18941 -> 18941 |

Correctness checks and exact-file fallback cost space in some apps, especially
cc65 builds; these are not presented as speed improvements. An isolated fresh
COPY/MOVE sharing comparison is byte-identical for COPY and +5 bytes for MOVE
on each CPU, with unchanged BSS. Combined changes above include driver/startup
fixes. No new runtime-speed or physical timing claim is made.

A two-byte 6502 HIGHBSS overflow was caught and resolved by narrowing two private
FAT cursors to their validated ranges. Existing memory/placement gates were not
relaxed; final gates pass, including the raw BANK low-code prefix. The 6502 ROM
stack margin remains 1873 bytes. ROMs remain padded to 32768 bytes each.

[Deployment manifest](CODE_AUDIT_FINAL_MANIFEST.csv) records baseline/final sizes
and SHA256 for all 64 changed deployed artifacts. Normal `output/rom` and
`output/sd/<cpu>` are staged together; managed emulator disks are refreshed.
No loose root object files remain. ATtiny firmware is unchanged.

## Test review and execution budget

Test review covers integration, fixture ownership/cleanup and fake/oracle
boundaries, supplemented by the accepted family reports; it is not a fresh
line-by-line proof of every historical assertion. Independent flat-buffer,
trial-division, integer synthesis, PCM contribution and peripheral fault oracles
remain separate from the production implementation. Lightweight CHECK/CPU-stop
macros and fixture-specific register fakes are intentional duplication. The
unreachable second array-write guest branch and duplicate preprocessor undef
were removed; the more complete first branch remains.

| Automatic evidence | Result / local log |
| --- | --- |
| Both production builds and memory gates | PASS: `audit-final-production-build.log`, final DIR/ATTRIB rebuild `audit-final-path-production.log`, `audit-final-memory.log` |
| FAT corruption/mutation/append | 51 scenarios plus independent label/root fixture per compiler: PASS, `audit-final-fat-complete.log` |
| Shared control/transaction/startup checks | PASS, `audit-final-control-complete.log`; later DATE/BANK/I2C-diagnostic/DEBUG/file-path fixtures each pass both compilers in their named `audit-final-*.log` |
| Native emulator | All 12 CTest groups PASS, `audit-final-emulator.log` |
| Real OS command and bank integration | Both CPUs PASS: `audit-final-command-integration.log` (6502 command cases), `audit-final-z80-integration.log`, `audit-final-cache-integration.log` |
| Boot monitor, file round-trip, shared consumers | Both CPUs PASS: `audit-final-boot-files.log`, `audit-final-vi-integration.log`; BASIC FILES and GAMECFG pass both CPUs in integration logs / `audit-final-6502-settings.log` |
| Host output layout and focused fixtures | PASS, `audit-final-output-layout.log` and focused parser/path/I2C/dump logs |

Logs live under `output/logs`; generated case images live under `output/tests`.
The [tracked result matrix](CODE_AUDIT_FINAL_RESULTS.csv) preserves passing scope after local logs are cleaned.
The first native path check exposed the root-stripping integration mismatch,
which was fixed before final acceptance. A new cached-game test initially read
stale retained bitmap pixels; it now requires a fresh title paint and passes
both CPUs. The initial command log retains that failed fixture attempt; its
cache result is superseded by the subsequent passing cache/Z80 logs.

Reproduce only the relevant row: `scripts/test_portable_fixture.ps1` provides
named compiler fixtures, `tests/basic/smoke.ps1 -Case ...` selects native guest
cases, and `scripts/test_vi_guest.ps1 -OnlyCase normal` checks the shared writer.
Use `make validate` for combined placement gates. Full BASIC releases, song
corpora and long gameplay stress were not repeated: their unchanged code and
prior evidence remain valid for this scope. Keep this selection rule for future
changes; more output or repeated execution is not stronger evidence by itself.

## Deliberate exceptions and follow-ups

The final repeated-text scan has 18 candidate families; all have dispositions:
small MKDIR/RMDIR frontend shells, SD error/reset boundaries, FAT permission and
metadata publication, allocation versus traversal, root/legacy versus subdirectory
lookup, mount versus writable-media preparation, directory create/remove,
RTC read/set transactions, CPU bus helpers, linker layouts, and independent test
fakes/mixer setup. Keep separate link units, lifetimes, transaction ordering and
CPU bus semantics where sharing would change behavior or link unused code.
Append/number/path/transfer duplication found earlier has been consolidated.
Future changes should revisit a retained family only with a concrete benefit.

Unresolved provenance is recorded in [THIRD_PARTY](../../THIRD_PARTY.md): original
Agfa-derived font/palette redistribution terms, representative LCD glyph origin,
exact historical X16 SD reference and Dincer Aydin's legacy LCD routine source/
license. Attribution review is complete as a classification exercise; those
missing facts are not declared resolved. No upstream authors were contacted.

FAT remains non-journaled and 16-bit block addressed; this is not power-loss
atomicity or filesystem repair. Raw LOAD/DEBUG/BANK commands are expert tools.
Serial standalone ESC still needs a clock-based parser deadline; BENCH raw
16-bit counters wrap modulo 65536. These are explicit follow-ups, not hidden
claims of new functionality. Electrical timing, fitter equivalence, full CPU
conformance, exact LCD CGROM and advanced device accuracy remain outside these
software checks. SIEVE acceptance is unchanged; revisit it on a CPU/clock/model
change rather than tuning the emulator to this workload.

## Focused physical handoff

Accepted on both systems by user report, 2026-12-06, for commit `807f773` and the recorded manifest. RTC coverage remains conditional on an attached clock. The procedure below is historical evidence, not a recurring test request. Flash each new ROM and refresh that CPU's SD
package together. No ATtiny reflash or audio/language release-suite repeat.
Use a disposable SD copy or test names that do not already exist.

1. Cold boot to the prompt; `DIR` should list files. Move the cursor past column
   31 by typing a few spaces and confirm it stays aligned; clear with Enter.
2. Paste these six short commands, confirming TYPE prints `AUDIT OK`:

   ```text
   ECHO AUDIT OK >J8AUDIT.TXT
   COPY J8AUDIT.TXT J8COPY.TXT
   MOVE J8COPY.TXT J8MOVE.TXT
   TYPE J8MOVE.TXT
   DEL J8AUDIT.TXT
   DEL J8MOVE.TXT
   ```

3. Run `BANK VERIFY 8 1`: expect PASS and a usable prompt afterward. This uses a
   scratch bank; run it directly after boot/file checks, without retained objects.
4. On a board with the RTC attached, `DATE` should still read the clock. An
   unconnected board's `RTC not found` is expected, not a request to rewire it.
5. Cached-game entry check: `CD GAMES`, run `BRICKRUN`, move the menu pointer and
   Ctrl-C; run bare `BRICKRUN` again and confirm pointer input still works, then
   Ctrl-C. No full gameplay/audio retest is needed.

These are five scoped checks per board, including conditional RTC coverage.
Record the board, manifest identity and failures rather than a long transcript.
This handoff is closed. Choose the next product task from
[NEXT_WORK](../NEXT_WORK.md). Do not carry these checks into unrelated changes.
