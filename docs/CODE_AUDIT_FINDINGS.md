# Source audit coverage and findings

2026-12-04; baseline `a0dcf23`. Reviewer: Codex, with user-supplied source
identification and hardware reports. This batch is committed at the user's
request as `e8cfdf1`. All three scoped hardware checks subsequently passed on both physical CPUs by user report, 2026-12-05.
This is an ongoing audit, not a declaration that every source file is reviewed.
The subsequent SNES firmware follow-up is committed as `ac7ed4d`. Its scoped hardware check passed by user report, 2026-12-05 (adapter/board count not specified).
The separate FAT mutation follow-up below is committed with its
own five-utility manifest and hardware check; ROM and firmware remain unchanged.

## Reproduce and navigate

Run `powershell -File scripts/audit_source.ps1` from the repository root.
`output/experiments/code-audit/inventory.csv` records paths, area, classification, line counts
and SHA256; `clones.csv` records repeated-text candidates. These are generated
reports, not review verdicts. Vendored implementations are inventoried but
excluded from clone extraction. Ignored build output is excluded.

Start with [architecture](ARCHITECTURE.md), [contributor guide](CONTRIBUTOR_GUIDE.md)
and [external origins](../THIRD_PARTY.md). The public ABI remains authoritative;
app-private FAT instances still exist because independently loaded overlays
need their own transaction state. Sharing source does not imply sharing state.

## Findings and decisions

| ID / paths | Decision and reason | Evidence / status |
| --- | --- | --- |
| A01 `src/apps/app_path.c` | Remove unused legacy path implementation. Live `app_path.h` routes through OS services. | Repository references/build inputs checked; empty-drive ABI probe added. |
| A02 `src/apps/app_fat_*.c`, `app_fat_prepare.*` | Share identical backend selection/init/FAT preparation. Preserve per-overlay state, error ordering and mutation boundaries. | FAT suite passes both compilers; COPY/MOVE save 25 bytes each on 6502, 26 each on Z80. Other single-use mutation utilities unchanged. Shared writer consumers tested separately. |
| A03 `dir.c`, `label.c`, `app_decimal*` | Share bounded decimal output; keep optional field padding in its own link unit. | Both-CPU zero/boundary/32-bit/width fixtures pass. DIR saves 120/128 bytes (6502/Z80); LABEL saves 26/26 including A02. A combined plain/padded object was rejected because it grew LABEL. |
| A04 CPU `common/platform_*.c` | Remove legacy LCD/LED implementations behind a no-ROM/no-stage/no-system guard. Supported apps already use SDK adapters. | Preprocessed token streams unchanged for both CPUs' ROM, stage0 and SYSTEM roles. Native CPU I/O differences remain intentional. |
| A05 `sys_parse.c`, `os_services.c`, `sys_string.c` | Validate first hex digit before reading a second byte; handle empty drive paths before looking at the next byte; allow `strchr` to find NUL. | Both compiler fixtures pass. Host AddressSanitizer catches the old one-byte-empty-string overread and passes the fix. Bank API probe exercises empty-path behavior. |
| A06 Agfa font/palette, 6502 runtime examples | Record verified immediate origins and retain cc65 notice. Restore full palette with user approval. | Font matches 2048 upstream bytes; palette matches 512. Both ROMs remain 32768 bytes. Asset hashes and emulator boot-upload comparison check content. Font/palette terms and exact `sbc.lib` build origin remain unresolved. |
| A07 `scripts/toolchain.ps1`, guest suite callers | Share MSVC guest harness setup; use separate object directories. Fix stale resource test dependency and VI writer selection. | Control suite passes. SIEVE and shared-writer guest cases run on both emulated CPUs; final rerun evidence in local audit logs. |
| A08 BASIC header / guest test | Collapse identical conditional constant definitions; remove unreachable repeated `batch-script` and file-module fault branches. | No interpreter feature change; first copies of the guest cases are retained. |
| A09 persistent development rules | Require provenance, reuse/readability review, measured linked effects and clean same-source baselines. | [Development](DEVELOPMENT.md), [Codex notes](CODEX_NOTES.md). Existing output contained stale binaries; fresh committed-source builds disproved an apparent Z80 size regression. |
| A10 `src/rom/commands.c` | Reuse the already-linked `sys_tokenize` instead of a private identical parser; remove the write-only load-byte counter. | Recovers 210/164 bytes of code (6502/Z80) and 2 bytes of BSS each versus the pre-cleanup audit ROMs. Both emulated ROM recovery monitors pass help, whitespace, unknown-command and argument-count checks; normal boot, palette and utility round trips pass with final ROMs. |
| A11 ATtiny SNES publication (2026-12-05 follow-up) | Update cached state only after enqueue succeeds; replay all four current states after a queued INPUT_LOST marker clears SDK held state. | Old firmware fails the full-queue regression; fixed standard/wheel profiles pass the input suite. Default AVR image adds 42 flash bytes and 1 BSS byte. [Evidence and scoped hardware check](ATTINY_SNES_RECOVERY.md); committed after the scoped hardware check passed by user report, 2026-12-05 (adapter/board count not specified). |
| A12 FAT mutation reuse (2026-12-05 follow-up) | DEL/REN/RMDIR reload and verify the located slot through one optional helper, preserving local permissions, deletion-before-free order and RMDIR's post-traversal reload. COPY/MOVE consume the same DEL implementation. | Fresh `ac7ed4d` baseline: 75–90 bytes saved per 6502 utility and 60–78 per Z80 utility; BSS unchanged. All 30 FAT cases, original contract comparisons, linked guest round trips and memory gates pass. [Report, hashes and one hardware round trip per CPU](FAT_MUTATION_REUSE.md); hardware-accepted on both CPUs by user report, 2026-12-05; committed with the runtime provenance and output-layout work. |
| A13 6502 runtime provenance (2026-12-05) | Establish archive composition and an output-only reconstruction; retain the accepted production library. | 508/509 members exactly match installed `supervision.lib` at cc65 `cc3c40c`; only custom `crt0.o` differs. Reassembling checked-in startup produces the identical accepted ROM. [Full evidence and script](RUNTIME_6502_PROVENANCE.md); investigation complete, no hardware retest. |
| A14 host output layout (2026-12-05) | Group historical root clutter into logs/experiments, preserve normal output folders, update audit/profile defaults and pass sweep OUTDIR through to make. | [Layout and retention policy](BUILD_OUTPUT.md); organizer regressions cover collisions, WhatIf, repeat runs, spaces and source-folder rejection. Fake sweeps verify output routing. Actual cleanup preceded tests; root stays at 10 folders plus README. Managed disks moved under emulator/images with default/legacy/custom-settings and refresh checks passing; hardware artifacts are unchanged. |
| A15 combined ATtiny recovery (2026-12-05) | Review maintained adapter modules and bundle confirmed keyboard/mouse replay, modifier, scan-code, reset and short-transfer fixes. Preserve SNES recovery, protocol and transport timing. | Six new scenario groups fail the old firmware and pass standard/wheel builds; the complete prior input suite passes. Main HEX is 5394 flash/226 static RAM bytes. [Evidence, final image/hash and three checks per adapter](ATTINY_INPUT_RECOVERY.md); hardware-accepted on both systems by user report, 2026-12-05; committed with the accepted ATtiny recovery batch. |

Size comparisons use fresh builds of `a0dcf23` with the same installed compiler
and flags, not previously staged binaries. No global optimization flags changed.
Tests and source changes are the reproducible evidence; ignored logs are local
working evidence, not a substitute for committed test recipes.

Focused validation commands (repository root, installed tools and existing
emulator library required):

```powershell
powershell -File scripts/test_control.ps1
powershell -File scripts/test_fat.ps1
& scripts/test_vi_guest.ps1 -OnlyCase normal,writer-missing
. scripts/toolchain.ps1
$null=Build-HostGuestHarness -Destination output/tests/audit-guest.exe
tests/basic/smoke.ps1 -Executable output/tests/audit-guest.exe -Case rom-monitor,audit-palette,audit-utilities,files,gamecfg,batch-script,sieve
```

For array parameters, run the commands inside PowerShell rather than passing
comma-separated arguments through another shell. Rebuild both SYSTEM/ROM images,
affected utilities, bank probes and shared writers first. All listed final guest
cases pass on both CPUs; SIEVE still reports the accepted 514/159 and 329/228
frame pairs. Both platform memory gates pass. The final hardware staging and
three scoped checks per CPU are recorded in [the hardware handoff](CODE_AUDIT_HARDWARE.md).
Hardware acceptance passed on both CPUs by user report, 2026-12-05; this does not reopen previous feature checks.

## Coverage and remaining work

| Area | Review so far / remaining |
| --- | --- |
| Entire repository | File inventory and normalized repeated-text scan. This is mechanical coverage only. |
| Shared OS, FAT adapters, SDK utilities | Reviewed touched path/parser/formatting/preparation code and callers; A12 also reviews DEL/REN/RMDIR selection, permission, publication and reload boundaries. Read-only/insertion directory loops remain separate semantic-review candidates. |
| CPU backends and ROM assets | Reviewed legacy LCD/LED guards, source origins and asset payloads; A13 establishes runtime archive composition and functional reconstruction. Preserve CPU-specific bus timing and assembly contracts. Further manual assembly review remains. |
| Apps, BASIC, VI, games, MOD | Earlier MOD/PCM/SIEVE audit slices remain linked from CODE_AUDIT.md. This slice reviews touched utilities, test consumers and selected string bounds; full manual app/parser/editor review remains. |
| Emulator | Inspected machine/scheduler and SD allocation/read-only-overlay boundaries; existing vendor notices retained. Full frontend, devices and core-integration review remains. |
| ATtiny / GAL / CPLD | Inventoried; inspected selected PS/2/coalescing/queue and logic-source documentation. Original `e8cfdf1` did not change firmware/PLD behavior. Follow-up A11 fixes SNES retry/resync; full firmware-state and logic-equation review remains. |
| Build and tests | Reviewed guest harness duplication and affected suite recipes; consolidated setup. Remaining scripts and independent-oracle dispositions need continued review. |

Repeated test fakes and native CPU kernels are not merged merely because text
matches: independent reference behavior and CPU bus semantics are valuable.
Directory/transaction loops, COPY/MOVE policy, and number-parsing helpers in
host memory reports remain candidates until their distinct contracts are checked.
Firmware follow-up A11 confirms the rejected-enqueue cache bug and missing
post-loss replay; the separate fix and regression are documented in
[SNES recovery](ATTINY_SNES_RECOVERY.md). Only that follow-up requires an
ATtiny update; the accepted `e8cfdf1` ROM/SD checks remain closed.

## Next bounded reviews

Keep the current hardware manifest frozen while acceptance is pending. Work
that changes a guest binary belongs to a later batch with its own scoped tests.

1. ATtiny SNES queue publication: implementation and deterministic tests are
   complete in the separate follow-up; the user reports the scoped hardware check passed, 2026-12-05. The firmware batch is committed after the reported hardware check. Broader keyboard/mouse held-state
   resynchronization is now implemented in A15; the user reports all three scoped
   hardware checks passed on both systems, 2026-12-05. Committed with the accepted ATtiny recovery batch.
2. FAT mutation A12 is implemented and hardware-accepted on both CPUs by user report, 2026-12-05; committed with the runtime provenance and output-layout work. Read-only/insertion loop candidates remain; preserve ownership,
   transaction order and COPY/MOVE policy in any further measured refactor.
3. Legacy runtime provenance/reconstruction A13 is complete. The output-only
   reconstruction is ROM-byte-identical; production build integration is
   optional later work and the accepted archive remains in place.
4. Continue app/parser/editor and emulator/frontend manual coverage. Record
   reviewed paths and concrete findings; do not turn a clone scan into a claim
   that every implementation or license has been checked.

Documentation-only handoff check, 2026-12-04: all local link targets in the
contributor guide, third-party index, audit guide/findings/hardware handoff,
BASIC source README and runtime README resolve. Vendored W65C02S/Z80 headers
and their LICENSE match all three pinned hashes in the chips provenance record.
This verifies the local pinned files, not upstream instruction-suite completeness
or the unresolved font/palette terms. Hardware artifacts still match the manifest.

## Technology disposition

Keep portable guest C and narrow measured CPU kernels; this audit establishes no
reason for a wholesale language change. Keep the existing C emulator core and
deterministic test interface while attribution and correctness are reviewed.
C# frontend/tooling, bounded Rust components and browser/Wasm remain possible
future prototypes under [the technology review criteria](CODE_AUDIT.md#language-and-framework-review),
not approved migrations or completed evaluations. They must demonstrate an
actual maintenance/safety/UI benefit without duplicating hardware models.
