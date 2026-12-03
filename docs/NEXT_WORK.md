# Remaining work: quick wins and shared foundations

Reviewed 2026-11-29 against WORK_STATUS, BASIC/GAME/CTRL-C plans, ROADMAP,
memory/VERA investigations and current app sources. Older unchecked design
tasks are not proof of missing implementations. Sizes below describe relative
scope, not time estimates or guaranteed hardware outcomes. Each row has its
own completion boundary; completing one does not close the whole BASIC plan.

Current milestone: math helpers and BASIC audio cleanup are accepted on both CPUs. Scrolling/four-image sprites are implemented; GFXCHK.BAS is the only remaining focused hardware scenario. Then move to the remaining shared sound work. Historical checks below are not cumulative.

## Current batch boundary

The [current batch](basic/completed/BASIC_VALIDATION_BATCH.md) reaches six distinct manual
scenarios per CPU: two string checks, graphical output/normal exit, graphical
Ctrl-C, four sprite instances and one direct native-game check. The user confirms that list passes on both CPUs (2026-12-02). Compiler artifact containment adds no
hardware test. Initial PRINT/LOCATE and four shared-image instances are now
implemented; scrolling, multiple images and the rest of the non-audio backlog
remain future work. All 140 final frozen emulator cases pass; both staged packages/images match.
Physical acceptance passes on both systems by user report (2026-12-02).

## Next measured optimization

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
[MEMORY_REVIEW.md](MEMORY_REVIEW.md): batching/cache changes improve PRINT and
drawing loops, while cold overlay traffic remains a major cost. Earlier
feature-by-feature measurements remain historical evidence in BASIC_PLAN.md.
The initial integer BASIC release profile is defined in
[BASIC_RELEASE_CHECKLIST.md](basic/BASIC_RELEASE_CHECKLIST.md); broader language
extensions are explicitly later work. Release acceptance remains separate.

## Quick, bounded wins

| Work | Scope | Whole item is complete when | Benefit |
| --- | --- | --- | --- |
| Common command-option helper | Small to medium | Agree existing command conventions; add an app-linked helper and migrate two appropriate consumers with error/help tests | Consistent options for diagnostics, editors and later apps; avoid a generic framework without consumers |
| VI search or bounded undo | Separate small to medium features | One feature with documented limits, dirty/save behavior and both-CPU tests | Useful editor improvement and possible EDIT reuse; optional, not an unfinished initial VI requirement |
| Focused hardware evidence | Small test session; diagnosis size unknown | Record repeated VERA version reads and current GAME verification on each board; give retained issues an explicit disposition | Can close individual investigation items; do not promise every VERA fault is a quick fix |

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
| Timed PSG effects | Medium | Shared nonblocking effect sequencing for BASIC and the complete game | Define channel ownership, timing/mute/cancel semantics; demonstrate one BASIC and one C consumer; check audible output separately from register writes; PCM/music remain later |
| Stack and I/O performance measurements | Medium, bounded measurement pass | BASIC, VI/EDIT, GAME, file commands and future ports | Measure worst-case stack, cold/warm overlay/SD costs and input latency on both CPUs; compare copying with compression including decompression/scratch cost; publish results and optimize only proven bottlenecks |
| Text-buffer/file/UI reuse for EDIT | Medium to large | Existing VI gap buffer, terminal view and checked writer are foundations | Deliver the distinct EDIT interaction model and documented capacity with save/error/cancel/dirty-state acceptance; remeasure before adopting the older 64 KiB target |
| Real-number/math backend | Large; start with feasibility measurements | General-purpose BASIC and the planned trajectory example | Choose numeric semantics/precision/overflow and measure code/BSS/stack/runtime on both compilers before broad language integration; not a quick parser patch |
| Sequential file/caching improvements and file APIs | Large if public semantics change | All SD-heavy apps; later BASIC file channels/records | Profile current paths first; define handles, errors, cache invalidation, cancellation and write safety; run FAT fault tests, memory gates and hardware checks |

The bounded shared text renderer is delivered; BASIC graphics mode still cannot
use normal console PRINT. Future cursor/layout support can build on TEXT, and
the complete game can use the existing C renderer for HUD/menu labels. Keep
graphics/session policy app-linked and preserve console/font/VRAM ownership.

Audio amplifier bring-up is complete by user report, 2026-11-30: both LM324
channels work after correction of a likely bad connection. Audible normal/error/
Ctrl-C mute and recovery are accepted on Z80. Repeat those audio checks on
6502 as separate release acceptance. The LM324AN DIP-14/+5 V/powered-speaker
setup has a [short stereo hookup guide](VERA_AUDIO_QUICKSTART.md); the earlier
diagnosis and scope procedure remain in VERA_AUDIO_BRINGUP.md.

## Remaining product and platform milestones

| Area | Remaining work / disposition |
| --- | --- |
| BASIC language | Beyond IF: real math, multidimensional arrays/OPTION BASE, string READ/DATA, further INPUT/file features, CONT semantics, structured source/procedures and formatted output. Select v1 requirements rather than treating every proposal as mandatory. |
| BASIC device surface | Graphics text/assets above; LCD and RTC/string-time bindings, validated low-level access and richer audio remain separate proposed extensions. Core input/frame/bitmap/PSG bindings are already delivered. |
| Complete game | Original Breakout-style model, collision/scoring/serve/lives, five levels, menus/HUD, three controls, PSG effects/mute, assets, tests, cleanup and physical acceptance. Existing GAME.COM is a diagnostic foundation. Large, finite deliverable. |
| Filesystem/shell | Random/in-place write semantics and BASIC file channels, mid-file COPY/MOVE cancellation with FAT cleanup/source preservation, broader shell features and portability review. File-boundary cancellation and current mutation commands are complete. |
| VERA/physical investigations | Exact installed firmware identity, SPI Slow Clock/Auto-TX discrepancy, retained banked-loading/read-counter issues, and missing explicit physical acceptance of particular audio/transfer paths. Keep confirmed fixes separate from electrical hypotheses. |
| Memory/build/portability | Measured stack/bank/cache/compression work and representative ABI/serialized-format/driver builds before new ports. Data banks and private overlays exist; do not reopen them as missing primitives. |
| Ctrl-C | Initial milestone complete. Remaining work is adverse-I/O/latency coverage, safe mid-file writes/copies and adoption as new long-running features arrive. VI deliberately returns to normal mode instead of discarding its document. |
| Interrupts | Resident vector/dispatch/acknowledgment, source wiring and bounded handlers on both CPUs. Large hardware/software milestone; current hosts remain polling. |
| Hardware/backplane/new CPUs | Board/backplane cleanup and staged 6809, 8088/8086, 68000 toolchain/boot/ABI/driver/app validation. Large projects; evaluate one port at a time. |
| Emulator | Feature development remains paused. Use existing builds for guest tests; resume accuracy/device/UI work only when requested. |
| ATtiny programming | Requirements documented in IN_SYSTEM_PROGRAMMING.md; hardware choice/read-only prototype/writer deferred. CPLD uses its existing JTAG header; on-board GAL programming is excluded. |

## Suggested sequence

Start a measured BASIC responsiveness pass now and keep performance/memory/code-
size improvements running alongside the feature sequence below. Identify the
largest current cold/warm bottleneck before choosing the first optimization.

1. Close the remaining gates in basic/BASIC_RELEASE_CHECKLIST.md on a frozen candidate.
   The first performance/memory pass is complete and hardware-accepted on both
   systems; finish the release test/fault/capacity sweep and stack coverage, plus
   the alternate amplifier and audible PSG checks. Further optimization remains ongoing.
2. Add timed PSG effects and complete the relevant physical checks.
3. Deliver the complete first game using those foundations.

Continue performance/memory/code-size work alongside this sequence, beginning
with BASIC's reported slowness; each change needs a bounded workload and measured
result. Keep real arithmetic as a separately
measured BASIC project; it is required for the trajectory example, not for the
integer C brick-breaker. EDIT and optional VI enhancements can then reuse the
accepted buffer/save/view services. This sequence is a recommendation; no new
feature implementation starts during this backlog review.
