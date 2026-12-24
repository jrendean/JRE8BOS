# Source audit coverage and findings

Current-source provenance follow-up, 2026-12-24: the five initial exceptions
are closed through authorized sourced replacements/retirement and explicit
reference sourcing. [Closure evidence](PROVENANCE_CLOSURE_20261224.md) supersedes
the historical open-rights findings below without reconstructing import dates.

**Current boundary, 2026-12-06:** the [all-area source audit and automatic checks](CODE_AUDIT_FINAL.md)
are complete. Final ROM/SD physical acceptance passed on both systems by user report, 2026-12-06 (`807f773`). Earlier remaining-work
sections below are historical; use the final coverage ledger and handoff.

2026-12-04; baseline `a0dcf23`. Reviewer: Codex, with user-supplied source
identification and hardware reports. This batch is committed at the user's
request as `e8cfdf1`. All three scoped hardware checks subsequently passed on both physical CPUs by user report, 2026-12-05.
This opening section records historical scope; the final all-area disposition and accepted hardware handoff are in CODE_AUDIT_FINAL.md.
The subsequent SNES firmware follow-up is committed as `ac7ed4d`. Its scoped hardware check passed by user report, 2026-12-05 (adapter/board count not specified).
The separate FAT mutation follow-up below is committed with its
own five-utility manifest and hardware check; ROM and firmware remain unchanged.

## Reproduce and navigate

Run `powershell -File scripts/audit_source.ps1` from the repository root.
`output/experiments/code-audit/inventory.csv` records paths, area, classification, line counts
and SHA256; `clones.csv` records repeated-text candidates. These are generated
reports, not review verdicts. Vendored implementations are inventoried but
excluded from clone extraction. Ignored build output is excluded.

Start with [architecture](../ARCHITECTURE.md), [contributor guide](../CONTRIBUTOR_GUIDE.md)
and [external origins](../../THIRD_PARTY.md). The public ABI remains authoritative;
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
| A09 persistent development rules | Require provenance, reuse/readability review, measured linked effects and clean same-source baselines. | [Development](../DEVELOPMENT.md), [Codex notes](../CODEX_NOTES.md). Existing output contained stale binaries; fresh committed-source builds disproved an apparent Z80 size regression. |
| A10 `src/rom/commands.c` | Reuse the already-linked `sys_tokenize` instead of a private identical parser; remove the write-only load-byte counter. | Recovers 210/164 bytes of code (6502/Z80) and 2 bytes of BSS each versus the pre-cleanup audit ROMs. Both emulated ROM recovery monitors pass help, whitespace, unknown-command and argument-count checks; normal boot, palette and utility round trips pass with final ROMs. |
| A11 ATtiny SNES publication (2026-12-05 follow-up) | Update cached state only after enqueue succeeds; replay all four current states after a queued INPUT_LOST marker clears SDK held state. | Old firmware fails the full-queue regression; fixed standard/wheel profiles pass the input suite. Default AVR image adds 42 flash bytes and 1 BSS byte. [Evidence and scoped hardware check](../completed/audit/ATTINY_SNES_RECOVERY.md); committed after the scoped hardware check passed by user report, 2026-12-05 (adapter/board count not specified). |
| A12 FAT mutation reuse (2026-12-05 follow-up) | DEL/REN/RMDIR reload and verify the located slot through one optional helper, preserving local permissions, deletion-before-free order and RMDIR's post-traversal reload. COPY/MOVE consume the same DEL implementation. | Fresh `ac7ed4d` baseline: 75–90 bytes saved per 6502 utility and 60–78 per Z80 utility; BSS unchanged. All 30 FAT cases, original contract comparisons, linked guest round trips and memory gates pass. [Report, hashes and one hardware round trip per CPU](../completed/audit/FAT_MUTATION_REUSE.md); hardware-accepted on both CPUs by user report, 2026-12-05; committed with the runtime provenance and output-layout work. |
| A13 6502 runtime provenance (2026-12-05) | Establish archive composition and an output-only reconstruction; retain the accepted production library. | 508/509 members exactly match installed `supervision.lib` at cc65 `cc3c40c`; only custom `crt0.o` differs. Reassembling checked-in startup produces the identical accepted ROM. [Full evidence and script](../completed/audit/RUNTIME_6502_PROVENANCE.md); investigation complete, no hardware retest. |
| A14 host output layout (2026-12-05) | Group historical root clutter into logs/experiments, preserve normal output folders, update audit/profile defaults and pass sweep OUTDIR through to make. | [Layout and retention policy](../BUILD_OUTPUT.md); organizer regressions cover collisions, WhatIf, repeat runs, spaces and source-folder rejection. Fake sweeps verify output routing. Actual cleanup preceded tests; root stays at 10 folders plus README. Managed disks moved under emulator/images with default/legacy/custom-settings and refresh checks passing; hardware artifacts are unchanged. |
| A15 combined ATtiny recovery (2026-12-05) | Review maintained adapter modules and bundle confirmed keyboard/mouse replay, modifier, scan-code, reset and short-transfer fixes. Preserve SNES recovery, protocol and transport timing. | Six new scenario groups fail the old firmware and pass standard/wheel builds; the complete prior input suite passes. Main HEX is 5394 flash/226 static RAM bytes. [Evidence, final image/hash and three checks per adapter](../completed/audit/ATTINY_INPUT_RECOVERY.md); hardware-accepted on both systems by user report, 2026-12-05; committed as `69245d7`. |
| A16 VI frontend lifecycle | Reset both owned object IDs at entry so failed cached launches cannot release a foreign catalog object. | Old frontend fails the relaunch regression; fixed allocation/catalog/cleanup scenarios pass on both compiler targets. BASIC's corresponding startup already resets its IDs. [Scope and evidence](../completed/audit/VI_CODE_AUDIT.md); implemented and committed in the 2026-12-05 VI/BASIC audit batch. |
| A17 shared text-buffer gap movement | Copy complete scratch chunks even when the gap is narrower; read-before-write and movement direction protect overlap. | 255-byte, one-byte-gap moves fall from 510 to 8 storage calls in each direction. Independent randomized/bounds/fault fixtures pass on both targets. VI overlay saves 29/16 bytes (6502/Z80); no added workspace. [Measurements](../completed/audit/VI_CODE_AUDIT.md); implemented and committed in the 2026-12-05 VI/BASIC audit batch. |
| A18 VI fixture build | Reuse the existing portable fixture runner instead of private compiler/startup/simulator recipes. | Both-compiler model/lifecycle fixtures and all five VI guest cases on both emulated CPUs pass. Explicit object routing is retained. [Reproduction](../completed/audit/VI_CODE_AUDIT.md); no mandatory hardware repeat for this bounded lifecycle/copy change. |
| A19 BASIC I/O/memory boundary wrappers | Remove two pass-through functions and call the existing `basic_boundary` helper directly; retain caller cursor updates and error policy. | Fresh same-toolchain builds save 24/41 package payload bytes (6502/Z80), with unchanged BSS/banks. Existing language and compiler fixtures pass; [scope, manifest and guest/profile evidence](../basic/PARSER_CODE_AUDIT.md). Implemented and committed in the 2026-12-05 VI/BASIC audit batch. |
| A20 BASIC parser/ownership review | Retain distinct INPUT/DATA, VAL and expression policies; document publication, callback rebinding and intentional branch-parser separation. | Shared line-number trial grew BASICMEM 157/86 bytes (6502/Z80); rejected and reverted. BASIC cached-launch IDs already reset correctly. [Reviewed paths and decisions](../basic/PARSER_CODE_AUDIT.md); subsequent input/device review is recorded in A21–A22. |
| A21 BASIC retained-input ordering | Capture before checking local loss, so the loss marker precedes any fresh retained state; keep shared SDK reduction. | Old frontend fails the regression. Fixed production fixture passes both compilers; overflow, 3,400-report 80 Hz controls and batch-input emulator cases pass both CPUs. BASIC.COM stays 4723 bytes on 6502 and shrinks 4194→4193 on Z80; BSS unchanged. [Scope and current manifest](../basic/INPUT_CODE_AUDIT.md); committed in the 2026-12-05 VI/BASIC audit batch; no mandatory hardware repeat. |
| A22 BASIC retained-bank read fault | Deliver the shared loss marker in the current POLL sample instead of ending the batch before reporting it. Integrate frontend/mouse regressions with the existing shared test helpers. | 6502 read/write fault and fresh-state cases pass; device cleanup fixtures pass both compilers, both memory gates pass. No duplicated state reducer, ABI or firmware change. [Evidence](../basic/INPUT_CODE_AUDIT.md); remaining media/resource and app coverage stays open. |
| A23 shared media/resource review | Retain existing sprite/file/VRAM and bank-transfer services, optional link units and distinct visibility/cleanup ownership. Explain bounded integer graphics algorithms. | Shared control, sprite-load and bitmap-text fixtures pass; no media behavior or performance change. [Scope and retained contracts](../completed/audit/SHARED_MEDIA_AUDIT.md); committed with VI/BASIC audit batch. Remaining app/SDK coverage stays open. |
| A24 resource EOF under bank exhaustion | On allocation exhaustion, probe EOF through the existing file-read service; retain failure cleanup if data remains. Reuse the failed allocation's fixed output byte as scratch. | Old loader fails empty/16/32/48 KiB exact-fit cases. Both-compiler boundary/segmentation/fault fixtures and native MODPLAY playback/hash/cancellation with 23 occupied banks pass. No additional data workspace or ABI/ROM change; MODPLAY grows 106/256 bytes (6502/Z80), including Z80 alignment. [Report and manifest](../completed/audit/RESOURCE_EOF_RECOVERY.md); complete. |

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
three scoped checks per CPU are recorded in [the hardware handoff](../completed/audit/CODE_AUDIT_HARDWARE.md).
Hardware acceptance passed on both CPUs by user report, 2026-12-05; this does not reopen previous feature checks.

## Historical coverage at the earlier batch boundary

| Area | Review so far / remaining |
| --- | --- |
| Entire repository | File inventory and normalized repeated-text scan. This is mechanical coverage only. |
| Shared OS, FAT adapters, SDK utilities | Reviewed touched path/parser/formatting/preparation code and callers; A12 also reviews DEL/REN/RMDIR selection, permission, publication and reload boundaries. Read-only/insertion directory loops remain separate semantic-review candidates. |
| CPU backends and ROM assets | Reviewed legacy LCD/LED guards, source origins and asset payloads; A13 establishes runtime archive composition and functional reconstruction. Preserve CPU-specific bus timing and assembly contracts. Further manual assembly review remains. |
| Apps, BASIC, VI, games, MOD | Earlier MOD/PCM/SIEVE audit slices remain linked from CODE_AUDIT.md. A16–A18 review VI/text-buffer/build paths. A19–A20 cover BASIC parser/module ownership. A21–A22 review fixed input retention, device dispatch and shared state/graphics-session consumers. Exact paths/limits are in their reports; remaining media/resource helpers and other app coverage stay open. |
| Emulator | Inspected machine/scheduler and SD allocation/read-only-overlay boundaries; existing vendor notices retained. Full frontend, devices and core-integration review remains. |
| ATtiny / GAL / CPLD | Inventoried; A11 and A15 review maintained adapter modules and correct SNES, keyboard/mouse and host-transfer recovery. The combined firmware is hardware-accepted on both systems. Logic-equation review remains separate; no PLD change is included. |
| Build and tests | Reviewed guest harness duplication and affected suite recipes; consolidated setup. Remaining scripts and independent-oracle dispositions need continued review. |

Repeated test fakes and native CPU kernels are not merged merely because text
matches: independent reference behavior and CPU bus semantics are valuable.
Directory/transaction loops, COPY/MOVE policy, and number-parsing helpers in
host memory reports remain candidates until their distinct contracts are checked.
Firmware follow-up A11 confirms the rejected-enqueue cache bug and missing
post-loss replay; the separate fix and regression are documented in
[SNES recovery](../completed/audit/ATTINY_SNES_RECOVERY.md). A15's accepted combined main HEX
supersedes it; the accepted `e8cfdf1` ROM/SD checks remain closed.

## Historical next reviews (superseded by final closeout)

Keep historical hardware manifests frozen; each follow-up has its own evidence. Work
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
future prototypes under [the technology review criteria](CODE_AUDIT_TECHNOLOGY.md),
not approved migrations or completed evaluations. They must demonstrate an
actual maintenance/safety/UI benefit without duplicating hardware models.

## Remaining audit continuation, baseline 21e2c7f

Implementation and final-validation progress is in [the current report](CODE_AUDIT_FINAL.md)
and [per-file coverage](CODE_AUDIT_COVERAGE.csv). Final review dispositions and passing automatic checks are complete; Physical acceptance passed by user report, 2026-12-06.

| ID | Decision / current evidence |
| --- | --- |
| A25 FAT append | Share one follow/allocate boundary path; reuse retained tails after failed publication. Both-compiler boundary/retry regressions pass. |
| A26 FAT malformed images | Bound mount geometry by BPB/FAT/addressability, restore MBR after a rejected candidate, validate cluster links, bound directory walks and respect whole-directory terminators. All 51 scenarios plus label/root fixtures pass both compilers; focused deployed-image checks pass. Physical acceptance passed by user report, 2026-12-06. |
| A27 resident paths | One lexical implementation, with drive/CWD/case policy in the existing OS adapters. Independent bounds/dot/case fixtures pass; resident image recovers space. Final SYSTEM savings: 418/471 bytes (6502/Z80). |
| A28 SD errors and reuse | Preserve timeout across framing/cleanup; distinguish failure FF from card-ready and share ACMD41 negotiation. Independent fault test fails the old writer; twelve host CTest groups pass. Final boot/file/consumer guest checks pass both CPUs; Physical acceptance passed by user report, 2026-12-06. |
| A29 Z80 startup | Repair the existing seed-plus-LDIR count. Real assembled canary fixtures pass zero/one and page-edge lengths; old code writes past a one-byte BSS. |
| A30 raw BANK diagnostics | Publish Z80 byte-read output after unmapping, and reject mapped bulk destinations. Whole-bank preservation test fails old VERIFY and passes fixed VERIFY/WRITE on both CPUs. |
| A31 emulator input | Match raw make/CHAR-or-NAV/break ordering; review dropped-input/focus state recovery. All twelve host CTest groups pass, including queue-overflow replay and discarded-break focus recovery. |
| A32 desktop settings | Centralize checked path resolution; reject truncated/stale paths, preserve flush failure and quote directory roots correctly. Native settings tests pass. |
| A33 I2C reads | Reuse bounded SCL stretch wait instead of immediate failure. Both-compiler normal/stretch/timeout regression passes; old code fails stretch. |
| A34 dump bounds | Stop a maximum-length 16-bit memory dump before its row index wraps. Full-length simulator fixtures pass both compiler targets. |
| A35 host helpers | Size reporting and memory validation share one number parser; baseline reports remain byte-identical. Build/test review is complete; fixture wrappers share the existing runner and redundant sweep branches are removed. |
| A36 documentation layout | Relocated 51 guides/reports into subject folders or completed batches, kept evidence beside its report, and updated navigation/source/tool references. All checked local Markdown link targets resolve. Final review dispositions are complete; physical handoff remains active. |
| A37 technology | [Disposition and prototype gates](CODE_AUDIT_TECHNOLOGY.md): retain guest C/private kernels and one C emulator core; evaluate future C# presentation, bounded Rust components or Wasm through explicit measured gates. No migration or unperformed benchmark is claimed. |
| A38 bank catalog capacity | Reject oversized object descriptors before claiming banks. The old resident fails the new negative-capacity probe; fixed probes pass both CPU guests. |
| A39 console cursor | Preserve the high X byte for the VERA editor cursor beyond column 31. Old resident wraps at 256 pixels; the new column-44 regression passes both CPU guests. |


| ID | Final decision / evidence |
| --- | --- |
| A40 COPY/MOVE | One compile-time frontend implementation with thin command wrappers; all thirteen transaction/cancel scenarios per command pass both compilers. Isolated COPY is byte-identical; MOVE costs five bytes per CPU. |
| A41 drive checks | ECHO/REN/MKDIR/RMDIR/TOUCH reuse existing OS drive/strip policy, including empty-string bounds. Actual bad-drive commands fail correctly on both CPU guests. |
| A42 DATE overflow | Check unsigned decimal range before multiplication; 98304/65537 cannot wrap into valid options. Both-compiler parser fixtures and real DATE rejection pass. |
| A43 DEBUG headers | Reject short Intel HEX records before forming field pointers. Guard fixtures and real LOADHEX failure pass; raw-memory diagnostic policy is unchanged. |
| A44 I2C diagnostics | Initialize read outputs, preserve read failure independently of data and count restore failure. Both-compiler fault fixture passes. |
| A45 cached game entry | Reset BRICKRUN initialized DATA policy/pointer coordinates at entry. Two consecutive bare-name launches receive fresh menu input on both CPU guests. |
| A46 BANK diagnostics/EOF | Widen verification failure count, avoid failed-read ODUMP data, and probe exact-fit EOF before allocation failure. Both-compiler 256-failure/restore/EOF/cleanup fixtures and one-free-bank actual load pass. |
| A47 exact file paths | DIR bare-file fallback and ATTRIB absolute-root lookup share app-linked splitting over OS services. Preserve root intent before normalization; isolated bounds and real OS/CWD checks pass both CPUs. Linked correctness cost is recorded in the final report. |

## Final retained exceptions and open facts

All 18 final repeated-text families have explicit retention reasons in the
[closeout](CODE_AUDIT_FINAL.md#deliberate-exceptions-and-follow-ups): transaction
publication/lifetime, optional link units, CPU buses/layouts and independent test
oracles. No mechanical match is silently labelled a defect or a speed win.
The coverage CSV distinguishes test-contract review and inherited evidence from
implementation review; vendor and generated records have their own levels.

Known source/license gaps remain in THIRD_PARTY.md, with fresh comparison evidence
and explicit closure conditions in [the provenance follow-up](../completed/audit/PROVENANCE_REVIEW.md).
Serial standalone-Escape and BENCH counter-range follow-ups are complete; use
[the current backlog](../NEXT_WORK.md) for optional extensions and standing
performance/reuse practices. Physical acceptance of the final ROM/SD batch is complete by user report, 2026-12-06;
no new ATtiny/audio check is requested. Historical accepted evidence stays closed.
