# Remaining work: quick wins and shared foundations

Current batch: [BASIC loading/transfer performance](basic/completed/TRANSFER_BATCH.md). Automatic checks and CACHECHK.BAS pass on both physical systems by user report, 2026-12-06. This batch is closed; do not repeat its hardware checks. Deferred language/storage designs remain deferred.

Current bounded follow-up: [BASIC engine atom fast path](basic/completed/ENGINE_ATOMS.md) is complete and hardware-accepted on both systems by user report, 2026-12-06. No repeat check is needed. Further performance work should prioritize measured module-copy/cold-load cost; this small parser improvement does not remove that bottleneck.

2026-12-06: the [all-area code audit](audit/CODE_AUDIT_FINAL.md) and automatic
validation are complete. **The final ROM/SD batch (`807f773`) passed its scoped hardware checks on both systems by user report, 2026-12-06.** The handoff is closed.
Deployment hashes and measured costs are recorded; no ATtiny reflash or repeated
audio/language release acceptance is required.

Next, choose a bounded product task: BASIC latency/memory profiling,
MOD player controls/effects/tracker work, or generic game-defined settings.
Background game music remains a separately budgeted shared-service design.
Emulator feature work remains paused. Keep ongoing optimization/reuse review
alongside delivery rather than reopening the completed audit as an endless task.

Explicit follow-ups from the audit:

- Recover documented missing origin/license facts in THIRD_PARTY.md without
  guessing; replace uncertain representative assets only as an explicit change.
- Add a clock-based timeout for standalone serial ESC parsing when prioritized;
  do not use CPU-speed-dependent polling counts.
- Define wider BENCH totals or clearly labelled modulo-65536 raw counters before
  using it for larger transfers; keep SIEVE's accepted CPU/clock comparison.
- Continue measured code/RAM/stack/copy improvements with independent oracles,
  fresh baselines and the smallest relevant compiler/emulator cases.

## Historical progress records

Later closure above supersedes earlier statements about remaining audit scope.
Product milestones farther below retain their own completion boundaries.

2026-12-05 [combined ATtiny recovery](completed/audit/ATTINY_INPUT_RECOVERY.md) bundles the
confirmed keyboard/mouse state, modifier, framing, reset and host-abort fixes
with accepted SNES recovery. Both firmware profiles pass automated checks.
The user reports all three scoped checks passed on both systems, 2026-12-05;
no further hardware check is pending. No ROM or SD update. Committed with the accepted ATtiny recovery batch.
After this batch, continue the BASIC/VI and remaining manual code audit; read-only
and insertion FAT scans remain separate measured-cleanup candidates.

2026-12-05 [output layout](BUILD_OUTPUT.md) is organized and validated; logs and
experiments no longer crowd the deployment folders. No hardware check is needed.
This host-tooling change and the completed runtime provenance work are committed with
the hardware-accepted FAT cleanup commit. Remaining manual audit coverage stays open.

2026-12-05 [6502 runtime provenance](completed/audit/RUNTIME_6502_PROVENANCE.md) is resolved:
stock cc65 Supervision runtime plus the checked-in custom startup reconstructs
the accepted ROM byte for byte. No runtime replacement or hardware check is
needed. Continue remaining app/parser/editor, firmware and emulator attribution/
readability coverage; read-only/insertion FAT loops remain separate candidates.

2026-12-05 [FAT mutation reuse](completed/audit/FAT_MUTATION_REUSE.md) is implemented, automatically
validated and hardware-accepted on both CPUs by user report, 2026-12-05. The batch is committed; only COPY/MOVE/DEL/REN/RMDIR.COM changed.
Runtime reproducibility is now established; continue the remaining manual audit.
Read-only/insertion directory-loop consolidation stays a separate candidate.

2026-12-05 [ATtiny SNES queue recovery](completed/audit/ATTINY_SNES_RECOVERY.md) is implemented
and passes standard/wheel input tests and AVR builds. The user reports the scoped hardware check passed, 2026-12-05; adapter/board count was not specified. The firmware batch is committed after the reported hardware check. ROM and SD artifacts remain the accepted audit build.
The SNES fix and acceptance notes are committed as `ac7ed4d`; the FAT follow-up
above preserves transaction semantics. Runtime reproducibility is resolved; remaining manual code coverage stays open.

2026-12-04 attribution/reuse audit batch is committed at the user's request;
the [three scoped hardware checks per CPU](completed/audit/CODE_AUDIT_HARDWARE.md) passed on both physical systems by user report, 2026-12-05. This batch is accepted; continue with the remaining bounded reviews.
It covers verified sources, readability/reuse rules, dead code, shared FAT setup
and decimal formatting, string safety and the restored ROM palette. See the
[coverage ledger](audit/CODE_AUDIT_FINDINGS.md) for completed slices and remaining
manual firmware, emulator, app/parser/editor and filesystem review. The broader
all-code audit stays open; inventory/clone detection does not replace review.

2026-12-04 PCM hard scrub accepted: **19836/9155 Hz stereo on 6502/Z80**,
up from the accepted 12207/6104-Hz `73612e0` baseline. Both full BLADERAV and
TAKME runs pass in the unchanged 10-MHz emulator. Hot channel/pitch/cache paths,
native spans, Z80 interleaving/copy and checked placement are improved; 6502
MODPLAY is 726 bytes smaller, while Z80 deliberately spends 292 bytes for speed.
See [PCM review](completed/audio/PCM_PERFORMANCE.md), [results](audio/MODPLAY_RESULTS.csv) and the
scoped hardware checks in [MODPLAY](audio/MODPLAY.md), accepted on both systems by user report (2026-12-04). Matching SYSTEM
and MODPLAY files are required. Older accepted batches below retain their own
scope; this does not implement background game music.

2026-12-04 current MOD batch: 3/4/EA/EB/EE, a bounded live VERA text panel and
the requested dedicated [optimization review](completed/audio/MODPLAY_OPTIMIZATION.md) are
implemented together. Shared bank reads/range checks, mixer tables/loops and
preparation buffer reuse are included. Both scoped hardware checks in MODPLAY.md
passed on both systems by user report (2026-12-04), closing this batch.
Background game music is a future TODO with its own worst-case audio/game CPU
budget, input dispatch and ownership contract; it is not implemented by standalone
playback. The broader repository audit remains in CODE_AUDIT.md.

2026-12-04 stereo update accepted: MODPLAY now runs at 12207/6104 Hz stereo on 6502/Z80, one third above the hardware-accepted mono rates. Both full-song TAKME emulator runs and portable reference hashes pass. Thin bulk writers retain shared mixer/FIFO/storage policy. Hardware found retained FIFO credit on a bare cached launch after PAN; that is corrected, exact cached relaunch tests pass on both CPUs, and the Z80 hardware fix is confirmed (2026-12-04). The user subsequently confirms 6502 stereo too, closing this bounded hardware batch; no further hardware checks are requested. See [MODPLAY](audio/MODPLAY.md).

2026-12-03 MOD quality upgrade: both CPU native mixer kernels, two-to-one sample preparation, 9155/4578-Hz profiles and shared ABI-002F wide reads/tail-bank reclamation pass automatic tests. The late 6502 TAKME underrun is reproduced and corrected in automatic full-song testing; full TAKME playback/natural completion is hardware-accepted on both CPUs (2026-12-04), closing this bounded regression; original low-rate playback and saved game settings remain hardware-accepted. See [MODPLAY](audio/MODPLAY.md) and [measurements](completed/audio/MODPLAY_PERFORMANCE.md).

2026-12-03: BRICKRUN hardware feedback batch accepted: user validates the mouse fix on 6502 and full game with mouse fixes on Z80. No further hardware checks are pending for this batch. Shared SDK settings and bounded collision/pacing evidence are now implemented; settings persistence/reset is also accepted on both boards. Strict worst-case timing and difficulty/release polish remain future work.

2026-12-03: [BRICK RUN](games/BRICKRUN.md) is a first playable standalone candidate: five embedded levels, integer model, menus, all three input paths, shared graphics/audio and both-CPU emulator checks. Physical play, pacing and further collision stress remain open; the complete-game milestone is not closed.

Reviewed 2026-11-29 against WORK_STATUS, BASIC/GAME/CTRL-C plans, ROADMAP,
memory/VERA investigations and current app sources. Older unchecked design
tasks are not proof of missing implementations. Sizes below describe relative
scope, not time estimates or guaranteed hardware outcomes. Each row has its
own completion boundary; completing one does not close the whole BASIC plan.

Current milestone complete (2026-12-02): math helpers, scrolling/four-image sprites and BASIC audio cleanup are accepted on both CPUs. Shared timed PSG effects are also hardware-accepted on both CPUs (2026-12-03); the complete game is the next planned feature milestone. Historical checks below are not cumulative.

## Prime-sieve benchmarks (baseline hardware comparison complete)

Requested 2026-12-04; [SIEVE](performance/SIEVE.md) now provides shared standard C and both native assembly passes, compact automatic repeated results and app-only compiler profiles. Baseline guest timing/correctness passes at 1, 10 and 20 MHz on both CPUs; speed-profile checks pass at 10 MHz. The one-command baseline hardware comparison matches every emulator frame count on both boards (2026-12-04); no timing-model adjustment is indicated.

- [x] Build a prime-sieve benchmark using [PlummersSoftwareLLC/Primes](https://github.com/PlummersSoftwareLLC/Primes)
  as the reference: one shared standard-C implementation built for every
  supported system, followed by an assembly implementation for each CPU
  (initially 6502 and Z80; extend as platforms are added).
- [x] Use the same algorithm, sieve bounds, representation and verified prime
  counts for comparable C/assembly runs. Document any intentional variants and
  memory-limit adaptations rather than presenting them as equivalent workloads.
- [x] Keep allocation/setup, serial output and timed sieve work clearly scoped.
  Record CPU, measured/configured clock, crystal, compiler/options, revision,
  memory use, elapsed time and work completed. Use timing independent of CPU
  speed, or an external timing method, so crystal swaps do not invalidate results.
- [x] Validate automatically and document a short repeatable physical procedure
  for comparing crystals, checking repeatability and spotting instability.
  Benchmark success alone is not whole-system timing or hardware qualification.
  Record upstream provenance/license terms for any reused implementation.

- [x] Record the one-command physical results on both configured 10-MHz boards: repeated C/ASM counts match exactly, 514/159 on 6502 and 329/228 on Z80. No emulator timing correction is justified by this workload.
- [ ] Extend the benchmark/timer backend and polling-gap validation as new CPU boards arrive.
- [ ] Investigate app/overlay-specific compiler flags elsewhere using bounded profiles and memory gates. SIEVE's speed preset improves C by about 21% on 6502 and 2% on Z80; that is not evidence for a global flag change.

## Source attribution and human readability (backlog)

- [ ] Audit all maintained code for borrowed, adapted or online-inspired work;
  add source comments and/or nearby README attribution with links, authors,
  upstream revision where known, license/notice requirements and local changes.
- [ ] Review comments for human understanding: explain module responsibilities,
  algorithms, invariants, memory/ABI ownership, hardware constraints and unusual
  optimization decisions where useful. Avoid line-by-line narration. Record
  uncertain provenance honestly rather than inventing an origin.

Track coverage, fixes and remaining gaps in the existing
[repository-wide code audit](audit/CODE_AUDIT.md#source-attribution-and-human-readability).
These tasks are recorded, not claimed complete.

## Shared persistent game settings (backlog)

Implemented boundary: [GAMECFG and shared SDK settings](games/GAME_SETTINGS.md).

- [x] One versioned codec, validated defaults/common/per-game overrides and OS reader.
- [x] Save through existing FWRITE from a safe fixed frontend; consolidate its build recipe for BASIC, VI and GAMECFG.
- [x] Mouse gain/inversion and keyboard/SNES speeds, independent of game physics.
- [x] BRICKRUN startup integration, native memory gates and unused-code/RAM recovery.
- [x] Both-CPU automatic persistence, corruption, reset, failure and control tests.
- [x] Accept the single saved-default/relaunch/reset physical scenario on both boards.

Graphical settings UI, extra preferences and persistent scores remain future
extensions. In-game bracket changes remain session-only.

- [ ] Generalize GAMECFG beyond its current four shared control fields. Each
  game must declare its options/types/defaults/ranges/choices once, discoverable
  by the generic utility and reused by the game. Define bounded metadata and
  extensible storage, inheritance/reset, schema evolution and version-1 migration;
  test two different game schemas without adding per-game utility code. Preserve
  existing writer reuse and measure both-CPU memory costs before integration.
  See [current contract and deferred design](games/GAME_SETTINGS.md#deferred-game-defined-options-and-discovery).

## Historical accepted six-scenario batch

The [current batch](basic/completed/BASIC_VALIDATION_BATCH.md) reaches six distinct manual
scenarios per CPU: two string checks, graphical output/normal exit, graphical
Ctrl-C, four sprite instances and one direct native-game check. The user confirms that list passes on both CPUs (2026-12-02). Compiler artifact containment adds no
hardware test. Initial PRINT/LOCATE and four shared-image instances are now
implemented; scrolling, multiple images and the rest of the non-audio backlog
remain future work. All 140 final frozen emulator cases pass; both staged packages/images match.
Physical acceptance passes on both systems by user report (2026-12-02).

## Accepted optimization history

Current candidate: [shared comparisons and string-commit placement](basic/completed/STRING_PLACEMENT.md).
Both CPU builds and language/compiler/memory checks pass; paired profiles show
12-13% fewer warm string cycles and 39-40% fewer LET string cycles. The tradeoff
is a larger control module and about 3-4% more cycles in short scalar/PRINT
samples. The intermediate 130-case sweep passes; the final combined batch passes 140.
Use BATCHCHK.BAS through the six-scenario guide above instead of the earlier
typed checks. No wider manual regression is requested. Audio remains paused.
After this bounded pass, use the [ordered non-audio BASIC backlog](basic/BASIC_NEXT_WORK.md),
starting with graphical PRINT/LOCATE and preserving direct native-app performance.

Sector-aligned overlay reads are implemented. Two-compiler boundary/fault
fixtures and all 126 frozen guests pass. Both SD packages/images are updated;
the user confirms all supplied hardware steps pass on both CPUs (2026-12-01).
This bounded optimization is complete.
Cold workloads improve 15–26% on 6502 and 17–31% on Z80 over accepted commit
04aad86, with about 48% fewer SD reads. The 6502 frontend recovers 26 bytes.
See basic/completed/OVERLAY_READ_PERFORMANCE.md for measurements and hardware steps.

Warm bank-copy/interpreter profiling is complete (2026-12-01), with 22 asserted
workloads, exact cycle conservation and identical traced/untraced timings.
Cached bank service dominates warm language cases: 72–92% on 6502 and 43–56%
on Z80, with substantial extra Z80 frontend copy/input overhead. No production
binaries changed. See [measurements and next experiments](basic/completed/BASIC_WARM_PROFILE.md).

The first measured optimization is implemented: a dedicated 256-byte Z80
restore buffer cuts warm language cycles by 33–43% and graphics by 15%.
All 63 frozen Z80 release cases pass, including sustained input; memory gates
pass and sampled stack margin remains 66 bytes. The 6502 frontend is
byte-identical. Only Z80 BASIC.COM changes; its SD package/image are updated.
[Short Z80 hardware checks](basic/completed/BASIC_RESTORE_BUFFER.md#hardware-checks) pass by
user report (2026-12-01). This bounded optimization is complete.

The 6502 resident copy C loop is now optimized: warm language cycles fall
10–13%, warm graphics 6%, and SYSTEM.BIN shrinks 42 bytes. All 63 frozen 6502
release cases pass, with unchanged stack margins and input transport timing.
Both CPU bank probes and memory gates pass; the Z80 kernel rebuild is
byte-identical. Only 6502 SYSTEM.BIN changes, and its SD package/image are
updated. The user reports all supplied
[6502 hardware checks](basic/completed/BANK_COPY_6502.md#hardware-checks) pass (2026-12-01).
This bounded optimization is complete.

Shared module-transition profiling is complete: all 22 workloads pass on both
accepted packages, with identical traced/untraced totals and unchanged binaries.
No same-module reloads occur in these samples. Repeated engine/service round
trips dominate; numeric array writes are the strongest bounded first target.
See [transition counts, copy budgets and scope limits](basic/completed/MODULE_TRANSITIONS.md).

The numeric-array write experiment is implemented in shared C. Requests unwind
to the guest adapter, which reuses the target/write helpers and resumes in the
same engine. Warm array cycles fall 49%/47% on 6502/Z80; restores fall 16→8.
All 128 frozen guests pass (64 per CPU), plus language/compiler/media and memory
checks. Overall sampled stack margins remain 145/66 bytes. The new focused case
also checks trailing syntax, IF/ELSE, nested targets and input/Ctrl-C.
Only BASIC.COM/BASIC.OVL change per CPU; both packages/images are refreshed.
[Hardware checks on both boards](basic/completed/ARRAY_WRITE.md#hardware-checks) pass by
user report (2026-12-01). This bounded optimization is complete.

That array-write milestone added 453/463 engine bytes and 0.2–2.6% more cycles
in other samples; startup grew about 2%. Its accepted 6502 engine reserve was
118 bytes, with 28 in the frontend.

A bounded shared lexer recovery is implemented: five overlays each shrink
20/22 bytes on 6502/Z80 (100/110 total stored payload bytes). The 6502 engine
now has 140 bytes free and BASICSTR gains 20; frontend reserves stay 28/322.
All 128 frozen guests, 256-byte helper checks with both compilers, language/media
suites, profiling and memory gates pass. Sampled stack margins remain 145/66.
Both SD packages/images are refreshed; [both-board hardware checks](basic/completed/CODE_SPACE.md#hardware-checks)
pass by user report (2026-12-01). This bounded recovery is complete.
The tradeoff is 1.6% higher warm scalar cycles on 6502, while sampled
Z80 warm cases improve up to 1.2%. Language behavior and all reservations are unchanged.

The combined parser optimization is complete and hardware-accepted on both CPUs
by user report (2026-12-01), with three focused interactive checks: shared C inline token matching and four internal
register-call annotations reduce warm scalar cycles 2.2%/7.2% on 6502/Z80.
Z80 recovers 464 stored payload bytes; 6502 spends 90 and BASICSTR has two
bytes free. No reservations or capacities change. All 128 frozen guests and
language/compiler, profile and memory checks pass; sampled stack margins remain
145/66 bytes. Both SD packages/images are refreshed with matching hashes. See
[measurements and both-board checks](basic/completed/CALL_CONVENTION.md).

Larger code-space recovery and string-commit/preparation placement remain
measured future work. Preserve the writer's 64-byte workspace, source/string/bank
limits, stack gates, errors and input/Ctrl-C checkpoints. Performance, code-size
recovery and selective CPU-specific work remain ongoing.

## Delivered baseline

The format-14 input follow-up is staged on both CPUs: 126 frozen guest cases
pass, including continuous 3000-report streams at 80 Hz and forced-overflow
recovery. File cursors accelerate shared reads, with no extra banks or resident
BSS. Both emulator images are refreshed. The user confirms all supplied
input/performance hardware checks pass on both systems (2026-11-30).
See basic/completed/INPUT_STACK_PERFORMANCE.md; broader release gates remain separate.

Both CPU ports have staged boot, bank objects, FAT mutation commands, RTC
software, cooperative cancellation, shared input/frame/bitmap/PSG services,
BASIC bindings and the initial VI edit/save/run workflow. BASIC private overlays,
checked FAT saves, code caching, and the four-bank service/cache reservation
are implemented. GAME remains a bitmap/sprite/input demonstration, not a
complete game. VI's initial scope is complete; undo/search and EDIT are separate.
Inline/nested BASIC IF/THEN/ELSE and shared opaque bitmap TEXT are now implemented
with examples and automated checks; the user reports all supplied hardware smoke steps worked (2026-11-29).
The C TEXTDEMO uses the same renderer. Current cold/warm measurements are in
[MEMORY_REVIEW.md](completed/performance/MEMORY_REVIEW.md): batching/cache changes improve PRINT and
drawing loops, while cold overlay traffic remains a major cost. Earlier
feature-by-feature measurements remain historical evidence in BASIC_PLAN.md.
The initial integer BASIC release profile is defined in
[BASIC_RELEASE_CHECKLIST.md](basic/completed/BASIC_RELEASE_CHECKLIST.md); broader language
extensions are explicitly later work. The selected release gates are complete on both systems.

## Quick, bounded wins

| Work | Scope | Whole item is complete when | Benefit |
| --- | --- | --- | --- |
| Common command-option helper | Small to medium | Agree existing command conventions; add an app-linked helper and migrate two appropriate consumers with error/help tests | Consistent options for diagnostics, editors and later apps; avoid a generic framework without consumers |
| VI search or bounded undo | Separate small to medium features | One feature with documented limits, dirty/save behavior and both-CPU tests | Useful editor improvement and possible EDIT reuse; optional, not an unfinished initial VI requirement |
| Focused hardware evidence | Small test session; diagnosis size unknown | Record repeated VERA version reads and current GAME verification on each board; give retained issues an explicit disposition | Can close individual investigation items; do not promise every VERA fault is a quick fix |

## Repository-wide audit and human maintainability

- [ ] Audit **all maintained code** for duplication/redundancy, fix confirmed findings in bounded changes, and record intentional exceptions with evidence. Include guest OS/apps, drivers/CPU backends, firmware/logic, emulator, tooling, generators and tests; inventory third-party/generated provenance too.
- [ ] Evaluate language/framework suitability separately for guest and host code, including C# (user preference), Rust and a browser emulator. Require a concrete problem, prototype/measurement and documented keep/change decision; no wholesale rewrite is selected.
- [ ] Make architecture, public contracts, workarounds, build/test reproduction and acceptance understandable without Codex or chat history. The [contributor guide](CONTRIBUTOR_GUIDE.md) is the entry point; fix gaps discovered during each audit slice.

The [audit plan](audit/CODE_AUDIT.md) defines full coverage, findings/fix records and completion criteria. The permanent reuse/handoff rule is recorded in DEVELOPMENT and CODEX_NOTES. This audit is planned, not completed by this documentation change.

## Standing performance, memory and code-size workstream

This remains ongoing across every feature slice; it is not an item that becomes
permanently complete after one optimization. The user reports BASIC.COM is still
slow. BASIC responsiveness is an active problem, even though input correctness
and the initial bindings passed hardware smoke. Track bounded improvements within this
standing workstream and publish their individual completion evidence.

- [x] Resolve the automated sustained-input finding on both CPUs. Original
  cold/warm cases and continuous 3000-report streams at 80 Hz now pass with
  exact totals and zero loss. Forced overflow reports loss and recovers. All
  126 frozen guests pass; input batch sizes, banked retention and file cursors
  remain within existing reservations. See INPUT_STACK_PERFORMANCE.md.
- [x] Repeat the supplied format-14 input/performance hardware checks on both
  boards. The user confirms all steps pass on 6502 and Z80 (2026-11-30).
  Preserve the format-13 loss report as historical evidence; broader release
  graphics/audio gates remain separate.
- [ ] Continue reducing or substantiating Z80 stack use before growing deep
  parser/string paths. The first C pass improves the mixed string-depth error
  margin from 26 to 105 bytes; the function suite now limits observed margin
  to 63 bytes. 6502 C stack retains 130 bytes in its deepest observed case.
  Keep the reservations and current language limits, inspect compiler-generated
  call/temporary costs and remeasure both CPUs after changes. These are observed
  samples with IRQ inputs disconnected, not a formal worst-case bound.
  Hardware checks for this bounded pass are in INPUT_STACK_PERFORMANCE.md.

- [ ] Investigate selective CPU-specific assembly behind existing C interfaces.
  The user reports the format-13 hardware smoke works on both systems, but Z80
  BASIC still feels slower (2026-11-29). Equal MHz does not establish comparable
  throughput or prove an inherent CPU limit. Profile bank/overlay transfers,
  SD/input paths and interpreter arithmetic/parsing; inspect generated code and
  compiler runtime calls before choosing a small optimization. Prefer a shared
  OS/platform improvement when it benefits several apps. Keep one portable C
  BASIC implementation, C-visible APIs and a portable fallback for future CPUs;
  do not create a separate assembly interpreter per processor. Close each
  optimization with size/stack/cycle/input-latency evidence and physical checks.
  This is investigation scope; the existing assembly approval rule still applies.

- Profile BASIC startup and ordinary programs: cold/warm SD reads, module loads,
  CRC work, expression/string reparsing, bank-service calls/copies and time spent
  servicing input or waiting for devices. Separate first-launch and steady-state
  costs; preserve readable workloads and before/after results on both CPUs.
- System-wide sharing review is tracked in
  [General Cleanup Items](ROADMAP.md#general-cleanup-items), including direct
  native-game paths alongside BASIC bindings. Review code and memory sprawl: duplicated app/module code, unnecessary always-
  linked helpers, repeated conversions/parsing, large live buffers, private
  caches and object lifetimes. Share behavior where consumers actually agree;
  measure abstraction overhead as well as savings. Prefer measured changes to
  a broad rewrite or new infrastructure without a concrete consumer.
- Record COM/overlay/resident/ROM size, fixed/overlay BSS, stack high-water, RAM
  banks/catalog slots, SD traffic and input/cancellation latency. Existing memory
  gates are minimum safety checks, not proof of efficient memory use.
- Compare plain copies with compression including compression/decompression
  time, scratch/stack/code cost, cold loading and repeated swaps. The current
  bank reservation is implemented; do not change it without evidence.
- Run the relevant behavioral/failure tests after each improvement, then use
  physical workloads to confirm practical gains. Keep public C contracts and
  both-CPU behavior aligned. Existing project rules still require explicit
  approval before introducing assembly based on measured C results.

Hardware measurements also provide emulator-accuracy evidence: run the same
deterministic workloads with matching clocks, binaries, SD layout and inputs;
compare elapsed time, I/O counts and, where available, bus/device traces.
Differences can expose CPU-cycle, wait-state, UART/SPI/SD or MMIO-model gaps.
Emulated cycle totals alone are not hardware timing evidence, and faster guest
code does not automatically make a device model more accurate. Keep old fixtures
as regression references; avoid optimizing the guest around an emulator defect.
Record discrepancies in emulator/docs/ACCURACY.md or PAUSED.md as appropriate;
emulator feature development remains paused until explicitly resumed.

## Work with the largest shared benefit

| Work | Scope | Consumers and reuse | Completion boundary |
| --- | --- | --- | --- |
| Further graphics text | Medium | Extend the shared TEXT renderer to graphical PRINT/LOCATE and richer layout | Bounded literal/scalar/array TEXT and C TEXTDEMO are implemented and hardware smoke steps are accepted. Define cursor/formatting semantics and budgets before further expansion |
| Further sprite/resource bindings | Medium | Expand beyond the delivered one-image, 16x16 SPRLOAD/SPRITE slice | Initial BASIC and C GAME consumers share checked loading; both-CPU guest checks and physical acceptance are complete (2026-11-29). Multiple sprites, sizes, resource formats and compression remain separate extensions |
| MOD player/tracker | Standalone playback accepted on both boards | Shared PCM, cached mixer and tracker core for native apps | [MODPLAY](audio/MODPLAY.md) supports bounded M.K. files up to 262140 bytes, 3/4/EA/EB/EE, stereo and a live text panel. The [PCM scrub](completed/audio/PCM_PERFORMANCE.md) and scoped hardware checks pass on both CPUs (2026-12-04), at 19836/9155 Hz on 6502/Z80. Additional effects, streaming, interactive UI/editing and background game music remain future work; the whole tracker item is not complete. |
| MOD stereo and live channel display | Implemented and scoped hardware checks accepted | Reuse shared PCM/mixer/tracker state; no duplicate decoder | Classic stereo panning, bounded dirty text fields and sampled-amplitude bars are implemented. Both full-song emulator runs and the scoped PCM scrub hardware checks pass on both CPUs (2026-12-04). Pause/browser/master controls, richer meters and tracker editing remain later milestones. |
| Timed PSG effects | Medium | Shared nonblocking effect sequencing for BASIC and the complete game | Shared caller-clocked finite sequencer, presets, BASIC EFFECT/FRAME and native SFXDEMO are implemented. Automated checks and all four focused physical checks pass on both CPUs (2026-12-03); this bounded item is complete; see completed/PSG_EFFECTS.md. PCM/music and MOD tracker work stay separate |
| Stack and I/O performance measurements | Medium, bounded measurement pass | BASIC, VI/EDIT, GAME, file commands and future ports | Measure worst-case stack, cold/warm overlay/SD costs and input latency on both CPUs; compare copying with compression including decompression/scratch cost; publish results and optimize only proven bottlenecks |
| Text-buffer/file/UI reuse for EDIT | Medium to large | Existing VI gap buffer, terminal view and checked writer are foundations | Deliver the distinct EDIT interaction model and documented capacity with save/error/cancel/dirty-state acceptance; remeasure before adopting the older 64 KiB target |
| Real-number/math backend | Large; start with feasibility measurements | General-purpose BASIC and the planned trajectory example | Choose numeric semantics/precision/overflow and measure code/BSS/stack/runtime on both compilers before broad language integration; not a quick parser patch |
| Sequential file/caching improvements and file APIs | Large if public semantics change | All SD-heavy apps; later BASIC file channels/records | Profile current paths first; define handles, errors, cache invalidation, cancellation and write safety; run FAT fault tests, memory gates and hardware checks |

The bounded shared text renderer is delivered; BASIC graphics mode still cannot
use normal console PRINT. Future cursor/layout support can build on TEXT, and
the complete game can use the existing C renderer for HUD/menu labels. Keep
graphics/session policy app-linked and preserve console/font/VRAM ownership.

Audio amplifier bring-up, stereo output and BASIC normal/error/Ctrl-C mute and recovery are accepted on both CPUs (2026-12-02). One LM324 amplifier is shared between boards. Keep the [stereo hookup reference](audio/VERA_AUDIO_QUICKSTART.md); the earlier investigation is retained in VERA_AUDIO_BRINGUP.md. The BASIC/native timed-effect consumer checks are also accepted on both systems (2026-12-03).

## Remaining product and platform milestones

| Area | Remaining work / disposition |
| --- | --- |
| BASIC language | Selected integer milestone is complete: math/random, strings and arrays, IF, read channels, graphics text/scrolling and four sprite resources. Later real math, multidimensional arrays, write/append, CONT, structured source and richer formatting remain optional/deferred. |
| BASIC device surface | Graphics text/assets above; LCD and RTC/string-time bindings, validated low-level access and richer audio remain separate proposed extensions. Core input/frame/bitmap/PSG bindings are already delivered. |
| Complete game | Original Breakout-style model, collision/scoring/serve/lives, five levels, menus/HUD, three controls, PSG effects/mute, assets, tests, cleanup and physical acceptance. Existing GAME.COM is a diagnostic foundation. Large, finite deliverable. |
| Filesystem/shell | Random/in-place write semantics and BASIC write/append channels (read-only channels are implemented), mid-file COPY/MOVE cancellation with FAT cleanup/source preservation, broader shell features and portability review. File-boundary cancellation and current mutation commands are complete. |
| VERA/physical investigations | Exact installed firmware identity, SPI Slow Clock/Auto-TX discrepancy, retained banked-loading/read-counter issues, and missing explicit physical acceptance of particular audio/transfer paths. Keep confirmed fixes separate from electrical hypotheses. |
| Memory/build/portability | Measured stack/bank/cache/compression work and representative ABI/serialized-format/driver builds before new ports. Data banks and private overlays exist; do not reopen them as missing primitives. |
| Ctrl-C | Initial milestone complete. Remaining work is adverse-I/O/latency coverage, safe mid-file writes/copies and adoption as new long-running features arrive. VI deliberately returns to normal mode instead of discarding its document. |
| Interrupts | Resident vector/dispatch/acknowledgment, source wiring and bounded handlers on both CPUs. Large hardware/software milestone; current hosts remain polling. |
| Hardware/backplane/new CPUs | Board/backplane cleanup and staged 6809, 8088/8086, 68000 toolchain/boot/ABI/driver/app validation. Large projects; evaluate one port at a time. |
| Emulator | Feature development remains paused. Use existing builds for guest tests; resume accuracy/device/UI work only when requested. |
| ATtiny programming | Requirements documented in IN_SYSTEM_PROGRAMMING.md; hardware choice/read-only prototype/writer deferred. CPLD uses its existing JTAG header; on-board GAL programming is excluded. |

## Suggested sequence

1. MODPLAY feasibility is accepted on both boards at the documented limited quality.
2. Shared SDK settings are implemented; the [saved-setting hardware check](games/GAME_SETTINGS.md) is accepted on both boards.
3. BRICKRUN bounded collision/layout stress and phase/pacing probes pass. A strict worst-case wall-clock contract and subjective difficulty/release polish remain future work.
4. MOD quality/wider-file loading, stereo and cached launch are accepted. The combined effects/display/optimization batch and its two focused hardware checks are complete on both systems (2026-12-04). Further effects, streaming and interactive player/tracker work remain separate choices. Background game music remains a future, separately budgeted shared-service milestone; see MODPLAY_OPTIMIZATION.md.

Shared PSG and the current BRICKRUN hardware batch are already accepted;
none of their old manual checks is reopened by this sequence.

Continue performance/memory/code-size work alongside this sequence, beginning
with BASIC's reported slowness; each change needs a bounded workload and measured
result. Keep real arithmetic as a separately
measured BASIC project; it is required for the trajectory example, not for the
integer C brick-breaker. EDIT and optional VI enhancements can then reuse the
accepted buffer/save/view services. This sequence is a recommendation; no new
feature implementation starts during this backlog review.
