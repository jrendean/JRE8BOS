> Historical snapshot retained during the 2026-12-06 planning-document cleanup. Old unchecked tasks and pending acceptance statements are superseded by the current [status](../../WORK_STATUS.md), [backlog](../../NEXT_WORK.md) and [roadmap](../../ROADMAP.md). This is evidence/history, not a current task list.

# Work status and completion boundaries

2026-12-06: [combined BASIC loading/transfer work](../../basic/completed/TRANSFER_BATCH.md) is implemented and automatically validated on both CPUs, including shared VI/GAMECFG loader consumers. Matching private-format-17 SD packages are staged; CACHECHK.BAS passed on both physical systems by user report, 2026-12-06. No further hardware check remains. No ROM/ATtiny update.

2026-12-06: [BASIC engine atom fast path](../../basic/completed/ENGINE_ATOMS.md) saves 1.66%/2.08% on the measured warm scalar loop (6502/Z80), costing 28/14 engine bytes. Both compiler/native fixtures, sampled stacks and memory gates pass. ATOMCHK.BAS passed on both systems by user report, 2026-12-06; no further hardware check or ROM/ATtiny update.

2026-12-06: the [repository-wide source audit](../../audit/CODE_AUDIT_FINAL.md) and
change-specific automatic checks are complete. All maintained areas have recorded
dispositions, with vendor/generated/test review levels distinguished. Known
source/license questions remain explicit in THIRD_PARTY.md; no invented terms.
The final ROM/SD batch (`807f773`) passed its scoped checks on both systems by user report, 2026-12-06;
ATtiny/audio and earlier language acceptance are not reopened. Current deployment
hashes are in the final audit manifest. SYSTEM saves 418/471 bytes (6502/Z80).

Documentation is regrouped under [the subject index](../../README.md), with accepted
reports beside their evidence in completed folders. Standing rules cover reuse,
attribution, readable contracts and economical, change-specific validation.

## Historical progress records

These retain the scope at each earlier boundary; later closure above supersedes
old statements that broader audit coverage was still open.

2026-12-05 [resource EOF recovery](../audit/RESOURCE_EOF_RECOVERY.md), baseline `dc63f6f`:
empty/bank-aligned files now load with exactly enough banks. The existing file
service probes EOF only after bank exhaustion; no new data workspace or OS ABI.
Both compiler fixtures, shared control suite, constrained native MODPLAY guest
PCM hashes/Ctrl-C/cleanup and memory gates pass. MODPLAY grows 106/256 bytes
(6502/Z80, including Z80 page alignment); rates and audio kernels are unchanged.
Only MODPLAY.COM changes in staged SD trees; managed emulator images are refreshed.
No mandatory hardware repeat. A24 is complete; broader code audit remains open.

2026-12-05 VI/BASIC audit batch is committed. [VI](../audit/VI_CODE_AUDIT.md) fixes cached
object cleanup and narrow-gap copying; [BASIC parser](../../basic/PARSER_CODE_AUDIT.md)
removes boundary wrappers; [BASIC input](../../basic/INPUT_CODE_AUDIT.md) fixes local
loss ordering and immediate bank-read fault reporting. Shared compiler fixtures,
focused both-CPU emulator cases and memory gates pass; no mandatory hardware
repeat. Matching VI/BASIC packages and managed SD images are refreshed. The input
manifest supersedes parser frontend hashes. ROM/SYSTEM/ATtiny/native games remain
unchanged. Fresh size, transfer-call and timing evidence is linked from each report.

[Shared media/resource review](../audit/SHARED_MEDIA_AUDIT.md) retains existing SDK services
and records a constrained-bank EOF follow-up (A24). The full repository audit
remains open: remaining app/SDK, FAT read-only/insertion, emulator/tooling and
logic coverage require separate bounded work.

2026-12-05 [combined ATtiny recovery](../audit/ATTINY_INPUT_RECOVERY.md) is implemented
and automatically validated in standard/wheel profiles. Includes held-key/button
replay after FIFO loss, independent modifiers/Caps repeat handling, Set-2 framing,
device reset/RX invalidation and loss reporting for incomplete host transfers.
Existing SNES and receive/motion tests pass; six new groups fail the old firmware
and pass the combined build. Main image: 5394 flash bytes, 226 static RAM bytes.
The user reports all three scoped hardware checks passed on both 6502 and Z80
systems, 2026-12-05. This batch is committed; no hardware check remains.
ROM, SYSTEM, SD files, pin map, clock delays and fuses are unchanged.

2026-12-05 [output organization](../../BUILD_OUTPUT.md): existing clutter was grouped
before validation. Root now has the normal 10 folders plus README; standalone
logs, experiments and loose historical probes are separated. Audit/SIEVE profile
defaults use the new experiment paths. Compiler-flag sweeps now pass OUTDIR to
make and keep their results/logs together. Host grouping/routing regressions,
audit default paths and exact-ROM runtime reconstruction pass; root remains
clean after those checks. Managed disks now live at
`output/emulator/images/<cpu>/sdcard.img`; image/metadata migration, safe refresh
and desktop default/legacy/custom-path tests pass. The rebuilt desktop uses
the new location; emulation core behavior is unchanged. Hardware artifacts are
unchanged; no hardware retest.

2026-12-05 [6502 runtime provenance](../audit/RUNTIME_6502_PROVENANCE.md) investigation
complete: 508/509 archive members match pinned cc65 `supervision.lib`; only the
custom startup differs. Rebuilding it from checked-in source produces the exact
hardware-accepted ROM. Inventory/reconstruction script and linked-member hashes
are recorded. Production archive, ROM and SD files remain unchanged; no hardware
check is needed. Ordinary-build integration is optional future work.

2026-12-05 [FAT mutation reuse](../audit/FAT_MUTATION_REUSE.md) is implemented and staged:
DEL/REN/RMDIR share exact-slot reload/verification instead of duplicate sector
scans; COPY/MOVE also benefit through their DEL linkage. Saves 75–90 bytes per
affected 6502 utility and 60–78 on Z80, with unchanged BSS. All 30 FAT scenarios,
baseline contract comparisons, both-CPU guest round trips and memory gates pass.
Only five OS utilities change; ROM, SYSTEM, BASIC/FWRITE and ATtiny remain as
accepted. The user reports the scoped file-operation round trip passed on both physical CPUs, 2026-12-05.
The firmware fix and preceding acceptance notes are committed as `ac7ed4d`;
this FAT follow-up is hardware-accepted and committed with the runtime provenance and output-layout work.

2026-12-05 [ATtiny SNES recovery](../audit/ATTINY_SNES_RECOVERY.md): confirmed and fixed
cached-state updates after rejected enqueues and missing snapshots after
INPUT_LOST. Both standard/wheel input suites pass; both AVR profiles build.
Main wheel image is 4812 flash bytes and 154 BSS bytes (+42/+1 versus a fresh
baseline). The user reports that the SNES hardware check passed, 2026-12-05; adapter/board count was not specified. No ROM, SYSTEM, SD or wire-protocol change; this is a separate
firmware batch, committed after the reported check, following accepted audit commit `e8cfdf1`.

2026-12-04 attribution/reuse audit is in progress. The
[coverage/findings ledger](../../audit/CODE_AUDIT_FINDINGS.md) distinguishes reviewed fixes
from remaining manual scope. This batch consolidates FAT setup and decimal
formatting, removes unused code, fixes short-string handling, records verified
external sources and restores the complete ROM palette. The palette still takes
512 bytes; both ROM images remain 32 KB. Asset checks and boot-upload comparisons
pass on both emulated CPUs. The user requested committing this batch before
hardware acceptance; all three checks subsequently passed on both physical CPUs by user report, 2026-12-05. Commit `e8cfdf1` is accepted for this scope. No ATtiny
reflash is involved. Matching SYSTEM, affected utilities
and FWRITE are now staged in `output/sd/<cpu>`, with refreshed emulator SD images.
ROMs are in `output/rom/<cpu>/rom_burn.bin`. The
[hardware handoff](../audit/CODE_AUDIT_HARDWARE.md) has three checks per board and a
hash manifest. Record hardware acceptance separately when reported;
the coverage ledger explicitly retains the broader audit's remaining work.

2026-12-04 [SIEVE benchmark](../../performance/SIEVE.md) implemented: shared standard C and complete 65C02/Z80 assembly, automatic repeated compact results and app-specific compiler profiles. Correctness/bitmap/cancellation and unchanged-emulator comparisons pass at 1/10/20 MHz for baseline, 10 MHz for speed. Only the new UTILS/SIEVE.COM is staged; SYSTEM/ROM remain unchanged. The user supplies both baseline C/ASM pairs on both physical boards (2026-12-04): every frame count matches the emulator exactly, 514/159 on 6502 and 329/228 on Z80 at the established 10-MHz configuration. This bounded comparison is complete; no emulator timing correction is indicated. Speed-profile hardware and other crystal speeds remain untested. Source attribution and high-level explanation are recorded; the repository-wide audit remains open.

2026-12-04 PCM hard scrub accepted: **19836/9155 Hz stereo on 6502/Z80**,
up from the accepted 12207/6104-Hz `73612e0` baseline. Both full BLADERAV and
TAKME runs pass in the unchanged 10-MHz emulator. Hot channel/pitch/cache paths,
native spans, Z80 interleaving/copy and checked placement are improved; 6502
MODPLAY is 726 bytes smaller, while Z80 deliberately spends 292 bytes for speed.
See [PCM review](../audio/PCM_PERFORMANCE.md), [results](../../audio/MODPLAY_RESULTS.csv) and the
scoped hardware checks in [MODPLAY](../../audio/MODPLAY.md), accepted on both systems by user report (2026-12-04). Matching SYSTEM
and MODPLAY files are required. Older accepted batches below retain their own
scope; this does not implement background game music.

2026-12-04 current MOD batch: 3/4/EA/EB/EE, a dirty-field VERA text panel and
the dedicated [MOD optimization review](../audio/MODPLAY_OPTIMIZATION.md) are implemented.
The review covers the engine and backing services, including shared resident
read/range fixes, measured native kernels and preparation-buffer reuse. The user
confirms both change-specific MODPLAY checks pass on both systems (2026-12-04),
closing this batch. Older stereo evidence below retains its original scope.
Background game music is a future task with a separate worst-case timing budget.

2026-12-04 stereo update accepted: MODPLAY now runs at 12207/6104 Hz stereo on 6502/Z80, one third above the hardware-accepted mono rates. Both full-song TAKME emulator runs and portable reference hashes pass. Thin bulk writers retain shared mixer/FIFO/storage policy. Hardware found retained FIFO credit on a bare cached launch after PAN; that is corrected, exact cached relaunch tests pass on both CPUs, and the Z80 hardware fix is confirmed (2026-12-04). The user subsequently confirms 6502 stereo too, closing this bounded hardware batch; no further hardware checks are requested. See [MODPLAY](../../audio/MODPLAY.md).

2026-12-03 MOD quality upgrade: both CPU native mixer kernels, two-to-one sample preparation, 9155/4578-Hz profiles and shared ABI-002F wide reads/tail-bank reclamation pass automatic tests. The late 6502 TAKME underrun is reproduced and corrected in automatic full-song testing; full TAKME playback/natural completion is hardware-accepted on both CPUs (2026-12-04), closing this bounded regression; original low-rate playback and saved game settings remain hardware-accepted. See [MODPLAY](../../audio/MODPLAY.md) and [measurements](../audio/MODPLAY_PERFORMANCE.md).

2026-12-03: BRICKRUN hardware feedback batch accepted: user validates the mouse fix on 6502 and full game with mouse fixes on Z80. No further hardware checks are pending for this batch. Shared SDK settings and bounded collision/pacing evidence are now implemented; settings persistence/reset is also accepted on both boards. Strict worst-case timing and difficulty/release polish remain future work.

Initial prototype evidence (superseded by the acceptance above): 2026-12-03 [BRICK RUN candidate](../../games/BRICKRUN.md): native game builds on both CPUs and is staged as GAMES/BRICKRUN.COM. Both production model/rectangle fixtures and emulator controls/help/restart/mute/input-loss/cleanup checks pass. Initial measured emulator play interval is 49/31 steps per second at 10 MHz on 6502/Z80; equal wall-clock speed and physical gameplay are not accepted yet. Full game release gates remain open. The preceding accepted PSG/docs work is committed as ba49f6c.

2026-12-03 [PSG effects accepted](../PSG_EFFECTS.md): shared presets/core now have BASIC EFFECT/FRAME and native SFXDEMO consumers. Both builds and focused BASIC/native emulator checks pass; twelve focused guests, shared-media/language regressions, sampled stack checks and both memory gates pass. All four focused hardware checks now pass on both boards by user report (2026-12-03); this milestone is complete; matching SD trees/images are refreshed. CIRCLE moves to FILE for device code space without changing the shared implementation or resource limits. Earlier 'integration next' notes describe the preceding core-only checkpoint.

2026-12-02: [repository-wide code/reuse and language/framework audit](../../audit/CODE_AUDIT.md) requested and planned; no whole-repository audit or migration is claimed complete. Permanent reuse/human-handoff rules are in DEVELOPMENT and CODEX_NOTES. The [contributor guide](../../CONTRIBUTOR_GUIDE.md) provides a reading/source/test/evidence map without requiring AI access.

[MOD corpus assessment](../audio/MOD_ASSESSMENT.md), 2026-12-02: four supplied M.K. files inspected read-only (3,073..196,625 bytes). Layout/sample/effect inventory and unchanged input hashes recorded; shared nine-byte trailers noted. Those unmeasured statements describe the initial assessment; current playback evidence is in MODPLAY.md.

Current snapshot (2026-12-02): selected integer BASIC gates, stereo amplifier bring-up and BASIC audio cleanup are accepted on both systems. PSG sequencer core/tests are complete locally; consumer integration is held for the next session. Dated entries below retain earlier measurements and superseded acceptance requests; they are not a cumulative test list.

[Timed PSG core](../PSG_EFFECTS.md) implemented (2026-12-02): caller-clocked finite sequences, channel isolation and cleanup; both production compiler fixtures pass. BASIC/native integration and audible effect checks remain next; no installed binaries changed. MOD player/tracker is added to NEXT_WORK as separate playback/PCM feasibility and later editing work.

[Scrolling and sprite resources](../../basic/completed/GRAPHICS_RESOURCES.md) implemented, emulator-validated and hardware-accepted on both CPUs (GFXCHK.BAS, 2026-12-02). This closes the selected integer BASIC milestone. BASIC audio normal END, deliberate error, Ctrl-C mute and recovery are now hardware-accepted on both systems; initial audio bring-up is complete. Shared timed PSG effects are the next sound slice.

[BASIC math helpers](../../basic/completed/MATH_HELPERS.md) implemented (2026-12-02), automated checks pass on both CPUs; hardware-accepted on both systems (2026-12-02). Scrolling and sprite resources are also accepted; see the current status above. User confirms LM324 left/right audio output on both CPUs with one shared amp; remaining sound work resumes after these BASIC batches.

[BASIC session/parser and loader recovery](../../basic/completed/SESSION_SPACE.md) completed automated validation (2026-12-02). Frontend free space is now 87/257 bytes and engine free space 56/2,303 bytes on 6502/Z80. Both memory gates and 12 final guest checks pass; no new hardware scenario. Near-term work is small math/random bindings, scrolling and sprites; storage/array extensions and larger language designs are deferred unless the demo needs them.

[BASIC read channels](../../basic/completed/READ_CHANNELS.md) implemented (2026-12-02); hardware-accepted on both systems by user report (2026-12-02). Two read-only channels, LINE INPUT/EOF and shared native text-reader services. Both emulator targets and physical systems pass; no further file-channel hardware check is pending.

[BASIC command dispatch recovery](../../basic/completed/COMMAND_DISPATCH.md) implemented
(2026-12-02), hardware-accepted on both systems by user report (2026-12-02).
CMDCHK.BAS passed; this bounded milestone is complete. Engine payloads
shrink by 387 bytes on 6502 and 558 on Z80; remaining engine space is 398/2,563
bytes. Warm scalar benchmarks use 6.28%/8.17% fewer cycles. Context, capacity,
bank/catalog limits, OS ABI and stack reservations are unchanged.

[FILES and shared parser recovery](../../basic/completed/FILE_SERVICES.md) implemented
(2026-12-02), hardware-accepted on both systems by user report (2026-12-02).
FILECHK.BAS passed; this bounded milestone is complete. Directory listing
uses the OS ABI, closes on success/error/Break, and shares literal-path parsing
with LOAD/SAVE. Line-number parsing and SAVE protection share existing helpers;
the SAVE buffer is removed. Read-only channels were delivered and accepted later; write/append remains future work.

[String DATA/READ](../../basic/completed/STRING_DATA.md) implemented (2026-12-02): mixed typed
literals and existing scalar/array targets use the shared DATA scanner and string
commit path. STRDATA.BAS passed on both physical systems by user report
(2026-12-02); this bounded feature is complete.

Separate [bitmap-clear follow-up](../../basic/completed/SCREEN_CLEAR.md): initial framebuffer
clear now precedes bitmap display, and shared clears use about 38% fewer warm
command cycles on both CPUs. Compiler models, twelve focused guest checks and
memory gates pass. The change-specific check was accepted on both CPUs; no repeat is pending.

BASIC six-scenario batch implemented (2026-12-02), hardware-accepted on both systems by user report (2026-12-02).
Includes shared comparison/argument helpers, string/control placement and LET
preparation avoidance; graphical PRINT/LOCATE; four instances of one sprite
image using shared native helpers; and contained cc65 object generation.
Logical sprite slots map to hardware 0,2,3,4, preserving the OS cursor at 1.
The intermediate performance milestone passes all 130 frozen cases. Both CPU
focused graphical/native tests, language/compiler fixtures and memory checks
pass; all 140 final frozen cases pass. Final paired profiles retain zero
warm SD reads: strings improve about 10%, LET strings 38%, with short scalar
and PRINT samples costing about 4-7% more. Source/string limits, 14 banks/four
slots, OS ABI and stack reservations are preserved; 6502 engine/frontend
reserves are 30/nine bytes. Native apps remain direct C/platform consumers.
Both SD packages/images are refreshed; 22 frozen and 28 staged hashes match.
Sampled stack margins are 129/64 bytes, with unchanged reservations.
Feature work stops at the user's six-scenario limit. Use
[the combined batch guide](../../basic/completed/BASIC_VALIDATION_BATCH.md), replacing earlier
manual lists for these changes. Audio/PSG work remains paused.

BASIC shared-comparison/string-placement candidate implemented (2026-12-01),
hardware-accepted on both CPUs by user report (2026-12-02). Comparisons share one result helper;
string commits move to the smaller control overlay after evaluation unwinds,
and LET string assignments skip redundant preparation. Warm string cycles fall
12.2%/12.9%, LET string cycles 39.4%/40.1% on 6502/Z80. Short scalar/PRINT samples
cost about 2.6-3.8% more cycles; total packages grow 1501/862 bytes. 6502 BASICSTR
reserve rises from two to 159 bytes; fixed frontend reserve becomes 13/297.
The control cache uses existing unused BASIC-A space before the input ring;
source/string limits, peak banks/catalog slots, OS ABI and stack reservations
are unchanged. Language/compiler, memory and 26 paired profile checks pass;
the intermediate 130-case release sweep passes. See
[tradeoffs and two focused hardware checks](../../basic/completed/STRING_PLACEMENT.md).
The [non-audio backlog](../../basic/BASIC_NEXT_WORK.md) recommends graphical PRINT/LOCATE
next. System-wide sharing review is tracked in ROADMAP; native games/apps
remain direct shared-service clients, with no BASIC runtime dependency.

Combined BASIC parser optimization complete, hardware-accepted on both systems
by user report (2026-12-01), using the three focused interactive checks: shared C token matching plus internal Z80 compiler
register calls reduce warm scalar cycles by 2.2% on 6502 and 7.2% on Z80.
Z80 recovers 464 stored payload bytes; 6502 spends 90 across five overlays,
leaving two bytes in BASICSTR. Existing region limits, capacities, callbacks,
OS ABI and stack reservations are preserved. All 128 frozen guests pass;
language/compiler, profiling and memory checks pass. Sampled stack margins
remain 145/66 bytes. Both SD folders/images are refreshed and all 18 staged
hashes match. See
[measurements, validation and both-board checks](../../basic/completed/CALL_CONVENTION.md).
Audio/PSG work remains paused.

Shared BASIC lexer code-space recovery complete, hardware-accepted on both
systems by user report (2026-12-01): ASCII checks and local whitespace scanning shrink
five overlays by 20/22 bytes each on 6502/Z80, totaling 100/110 stored payload
bytes. The 6502 engine reserve becomes 140 bytes and BASICSTR gains 20. BSS,
frontends, capacities, ABI, banks and stack reservations are unchanged. All 128
frozen guests pass, including input/recovery and 70 module failures; all 256
byte values are checked with both production compilers. Language/compiler/media,
profiling and memory gates pass; sampled stack margins remain 145/66 bytes.
Warm scalar cycles rise 1.6% on 6502; sampled Z80 warm cases improve up to 1.2%.
Both SD packages/images match frozen hashes. See
[per-region savings, tradeoffs and hardware steps](../../basic/completed/CODE_SPACE.md).
This is a bounded first recovery; larger structural work remains. Audio is paused.

Shared BASIC numeric-array write optimization complete, hardware-accepted on
6502 and Z80 by user report (2026-12-01): unwind to the guest adapter, reuse target/write
helpers and resume without a BASICMEM swap. Warm array cycles fall 49%/47%
on 6502/Z80, with restores reduced 16→8. All 128 frozen guests pass (64 per CPU),
including nested targets, trailing syntax, IF/ELSE, failure preservation,
input/Ctrl-C and 70 module-failure cases. Language/compiler/media checks and
both memory gates pass; sampled stack margins remain 145/66 bytes. Engine code
grows 453/463 bytes, leaving 118/1972 bytes; other sampled workloads cost
0.2–2.6% more cycles and startup about 2% more. All capacities, banks, ABI and
stack reservations are unchanged. Only BASIC.COM/BASIC.OVL change per CPU;
both SD packages/images match frozen hashes. See
[measurements, tradeoffs and both-board steps](../../basic/completed/ARRAY_WRITE.md).
Audio remains paused; code-space recovery is ongoing.

Shared BASIC module-transition profile complete (2026-12-01), baseline 5f82e1c:
host-only counters record 148 aggregated transfer rows and 116 function-entry rows across
22 passing workloads. Transfer payloads and cycle conservation pass; command
cycles/SD reads match untraced runs. The original five-workload mode also passes.
All 18 production files match accepted hashes; no hardware update is needed.
No same-module reloads occur in these samples. Four numeric array assignments
consume roughly half the warm array case in engine/memory copy round trips;
reusing existing write helpers inside the engine is the next experiment, within
its 571-byte 6502 reserve and unchanged stack/input limits. See
[measurements and scope](../../basic/completed/MODULE_TRANSITIONS.md). Audio remains paused.

6502 resident bank-copy C optimization complete, hardware-accepted by user
report (2026-12-01): advancing flat pointers/remaining length and narrowing the
16-byte chunk local reduces warm BASIC language cycles by 10–13% and graphics
by 6%. SYSTEM.BIN shrinks 42 bytes to 31,832, leaving 168 code bytes free;
resident BSS and all reservation/capacity/ABI limits are unchanged. All 63 frozen
6502 guests pass, including sustained input and 35 module-failure cases.
Sampled C-stack margin remains 145 bytes; minimum adapter phase remains 1,343
cycles. Expanded bank probes pass both CPUs, both memory gates pass, and the
Z80 kernel rebuild is byte-identical. Only 6502 SYSTEM.BIN changes; its SD tree
and managed image are refreshed. See [measurements and hardware steps](../../basic/completed/BANK_COPY_6502.md).
Reboot after copying the new kernel. Audio remains on hold.

Z80 BASIC restore-buffer optimization complete, hardware-accepted by user
report (2026-12-01): a dedicated 256-byte fixed buffer reduces warm language
cycles by 33–43% and warm graphics by 15%. All 63 frozen Z80 guests pass,
including continuous 3,000-report input, recovery and 35 module-failure cases.
Sampled stack margin remains 66 bytes; both memory gates pass. Z80 frontend
is 3646 bytes plus 896 BSS, ending at $3EBE with 322 bytes free. Shared layouts,
format, banks and capacities are unchanged. The 6502 rebuild is byte-identical
and its smoke/warm checks pass. Only Z80 BASIC.COM changes; its SD package and
managed emulator image are refreshed. See [measurements and hardware steps](../../basic/completed/BASIC_RESTORE_BUFFER.md).
Audio remains on hold; 6502 resident-copy profiling is next.

Warm bank-copy/interpreter profiling complete (2026-12-01): all 22 workload
checks pass on both CPU packages; traced/untraced cycles and SD reads match.
Warm language cases spend 72–92% (6502) / 43–56% (Z80) in cached resident bank
service, with additional Z80 copy/input overhead. Production binaries and
memory limits are unchanged; no hardware update is needed. Next experiments
are a bounded Z80 transfer-buffer increase and 6502 resident copy-loop work.
See [results and scope limits](../../basic/completed/BASIC_WARM_PROFILE.md). Audio remains on hold.

Sector-aligned overlay follow-up complete, hardware-accepted 2026-12-01: BASIC reads
at most 492 payload bytes first, then aligned sector chunks and an exact tail.
Cold workloads improve 15–26% on 6502 and 17–31% on Z80 over hardware-accepted
04aad86; warm PRINT is unchanged. The 6502 frontend recovers 26 bytes, leaving
28 bytes free; Z80 retains 581 bytes. BSS, banks, stacks, API and module format
are unchanged. All 126 frozen guests and both 21-case compiler fixtures pass;
memory gates pass. Only BASIC.COM changes on each board; overlays, kernels,
VI and FWRITE are byte-identical. Both SD packages/images are updated.
The user confirms the supplied CONTROLS, SAVE/reload and INPUT Ctrl-C/retry
checks pass on both 6502 and Z80 (2026-12-01). This milestone is complete;
broader release and paused audio checks remain separate. See
[measurements, manifests and test steps](../../basic/completed/OVERLAY_READ_PERFORMANCE.md).

Baseline 04aad86 retention/performance follow-up, hardware-accepted (2026-11-30): format-14
BASIC retains 2047 events in existing 6502 bank space and services input during
module transfers/POLL. Both CPUs pass 3000 continuous reports at 80 Hz,
forced-overflow recovery and INPUT cancellation. All 126 frozen guests pass,
including 70 module-fault checks; language/media, 54 FAT scenarios, control,
VI and memory checks pass. Both staged packages match their recorded hashes,
and both managed emulator images are refreshed. The user confirms all supplied
format-14 hardware steps pass on both 6502 and Z80: raw input, sustained
CONTROLS reporting/reset/exit, numeric/depth checks, array SAVE/reload and
INPUT Ctrl-C/retry. This accepts the focused input/performance milestone;
the separate 6502 audible checks remain on hold.

The shared per-handle FAT cursor uses existing handle storage without BSS growth.
Z80 cold workloads improve 40–54% and warm PRINT stays within 0.1% of baseline;
6502 cold workloads regress 18–22% and warm PRINT about 9%. Sector-aligned reads
and fixed-code recovery remain ongoing work. Current observed stack margins are
145/66 bytes on 6502/Z80. Source/string/bank/stack limits remain unchanged.
See [candidate results, measurements and hardware steps](../../basic/completed/INPUT_STACK_PERFORMANCE.md).
Audio/PSG development and 6502 audible acceptance remain on hold pending parts.

Initial C performance/stack pass, before the retention fix (2026-11-30): 6502 warm input delivery falls from
about 28 ms to 10 ms in the emulator, with clock phases still above 120 us.
Hoisting bank-loop calculations improves five fixed BASIC workloads by 1–5%
without extra RAM; SYSTEM.BIN shrinks 60 bytes and INPUT.COM 50. The 80 Hz
steady-input case still fails during cache/module work and remains open.
Smaller conversion windows and on-demand Z80 reference descriptors increase
the deepest observed Z80 margin from 26 to 63 bytes in focused cases; a long
VAL workload costs 1–2% more. Both CPU builds and memory gates pass. Hardware
acceptance is pending; see [measurements and test steps](../../basic/completed/INPUT_STACK_PERFORMANCE.md).
Audio/PSG work and 6502 audio acceptance are on hold pending parts, as requested.

Historical format-13 hardware follow-up, 2026-11-30: updated 6502 raw INPUT events appear normal.
CONTROLS continues to update totals/POLLS but reports loss samples 1, 2, 3, 3
over four reports. Basic input functionality is present; loss-free retained input
is not accepted. The remaining BASIC capture/buffering investigation stays open.

Historical release sweep and audio preparation (2026-11-29): frozen source `8551581`
has SHA-256 package manifests and a repeatable full guest/fault runner in
[BASIC_RELEASE_EVIDENCE.md](../../basic/completed/BASIC_RELEASE_EVIDENCE.md). Broader stack measurements
follow a 116-case matrix: 114 pass, including all 70 module-fault cases; the
two findings and cancellation follow-up are recorded separately. Measurements
leave 130 bytes of 6502 C stack and 26 bytes of Z80 shared system stack. A Z80
INPUT boundary test exposed stale edit characters after Ctrl-C; the frontend
now discards that cancelled edit. All six focused follow-up guests pass on
both CPUs, including 255-byte INPUT, numeric I/O, media cleanup, deep functions
and stack stress. Each BASIC.COM grows six bytes, with unchanged BSS/overlays;
frontend reserve becomes 18/541 bytes on 6502/Z80. Production memory gates pass.
The user confirms the supplied string/numeric INPUT cancellation and retry
checks work on hardware (2026-11-29), closing this focused regression check.
The 6502 80 Hz input stream still overflows the emulated adapter queue, even
after startup; retain this release finding and compare hardware before choosing
a transport/copy/capture optimization. The release is not complete.

The user confirms LM324AN DIP-14, +5 V and powered speakers. A new
[one-channel-first hookup](../../audio/VERA_AUDIO_QUICKSTART.md) gives power/bias meter
checks, stereo expansion and audible normal/error/Ctrl-C tests. The user now
hears tones through one built LM324 channel (2026-11-29). The second channel
is not built. One VERA output feeds pin 3; pin 1 feeds both powered-speaker
inputs through the coupling capacitor and resistor, duplicating one channel.
VERA outputs are not joined; the suspected speaker-side issue remains unconfirmed.
Single-channel audible bring-up is established on Z80; 6502 audible acceptance
and stereo routing remain open.
The user reports the BASIC tone example now works after replacing the invalid
`FRAME 120` with `FRAME 60:FRAME 60` (2026-11-29). The user then confirms normal
completion, error and Ctrl-C all mute, and a subsequent normal run recovers.
This accepts the current single-channel BASIC audio/cleanup path on Z80 only,
as explicitly confirmed by the user.

Audio amplifier bring-up complete, 2026-11-30: the user reports both channels
working after correcting a likely bad connection and requests closure. No failed
speaker or IC was established. The short guide now contains final stereo wiring;
scope troubleshooting is retained in VERA_AUDIO_BRINGUP.md. The earlier mono
configuration above is historical. Z80 audible cleanup is accepted; repeat on
6502 as separate CPU acceptance. The overall BASIC release remains open.

Performance/memory candidate (2026-11-29): shared command/execution text removes
an 80-byte duplicate; 96-byte transfers use 32 bytes of that saving, leaving
48 fewer fixed BSS bytes per CPU. Frontend reserve is now 24/547 bytes on
6502/Z80. Non-editing commands keep engine/I/O caches, and safe adjacent device
statements batch in BASICDEV. Warm graphics-loop cycles fall 53.2%/64.8%, with
no SD reads; the three-PRINT test improves a further 33.4%/35.4%.
Representative stack samples stay within existing regions; RLE grows the tested
payloads and is not adopted. See [MEMORY_REVIEW.md](../performance/MEMORY_REVIEW.md).
That historical candidate used a matching format-13 context; FWRITE/VI stayed
version 12 and byte-identical. The user reports the supplied smoke works on both
physical systems (2026-11-29). Z80 BASIC still feels slower; the cause is not
established. Selective per-CPU optimization investigation is tracked in
NEXT_WORK.md. This completes the bounded performance/memory milestone, not the
full release; audible PSG and final-candidate gates remain open.

Initial integer BASIC release scope is defined in
[BASIC_RELEASE_CHECKLIST.md](../../basic/completed/BASIC_RELEASE_CHECKLIST.md). Features are implemented;
the input-rate finding, final physical candidate checks and audible PSG remain
open. Stack/performance evidence is recorded separately from those acceptance
gates. Real arithmetic and broader language extensions are later releases.

Sprite/performance follow-up (2026-11-29): bounded SPRLOAD/SPRITE, shared exact-size
16x16 loading in BASIC and C GAME, and SPRITE.BAS are implemented. Both-compiler
loader/device checks and both-CPU sprite guests pass. The user confirms all
supplied sprite, cancellation/restart and GAME smoke steps work on both physical
systems (2026-11-29); this bounded milestone is complete. Consecutive PRINT
batching reduces warm three-PRINT cycles by 39.5%/46.4%
on 6502/Z80; larger I/O code adds 2.5..4.9% in cold language workloads. BASICIO
recovers 198 bytes of private BSS on both CPUs. Ctrl-C no longer remains in the
ordinary event FIFO after its priority cancellation is consumed, preventing a
later POLL from breaking another run. See basic/BASIC_PLAN.md for measurements and
basic/BASIC_REFERENCE.md for syntax and hardware steps. Performance work remains open.

Reviewed 2026-11-29. This index reconciles older checklists with current code.
Detailed plans remain design references; unchecked historical prototype tasks
do not establish that shipped code is missing. Record hardware acceptance
separately from automated tests.

## Current sequence

Mouse/wheel recovery is hardware-accepted on both CPUs. Z80 RTC detection is
also restored; the RTC is currently attached only to Z80.

Initial VI is accepted and committed. See [NEXT_WORK.md](../../NEXT_WORK.md) for
the current quick-win/shared-work review. The CPLD already has a JTAG header;
retain that programming path. No on-board GAL programmer is planned. ATtiny
programming requirements are documented for later; no implementation starts now.

Standing priority: BASIC remains slow. Continue measured performance, memory
reduction and code-sprawl review across apps/OS/builds, alongside feature work.
Close individual improvements with before/after evidence; never mark general
optimization permanently complete. See NEXT_WORK.md for measurements and the
connection to hardware-backed emulator accuracy checks; emulator work stays paused.

Audio bring-up is complete: stereo LM324 output and BASIC normal/error/Ctrl-C mute and recovery are accepted on both CPUs (2026-12-02). Timed-effect consumer integration and its audible acceptance remain separate work.

## Current physical investigations

BASIC input recovery is hardware-accepted on both Z80 and 6502, 2026-11-29.
The latest ATtiny receive-integrity firmware resolves the reported false wheel
events; the user confirms correct operation on both systems.

- [ ] Measure remaining layout/compression alternatives on both CPUs. The
  four-bank service/cache allocation is implemented, so it is no longer an
  open reservation/design task. Compare compression/decompression plus transfer
  time with plain copying, including code bytes saved, scratch/stack needs,
  cold-load versus repeated-swap cost and input-service latency. Change the
  existing layout only where measurements show a benefit.
- [x] Restore mouse movement/buttons/wheel reporting on both Z80 and 6502:
  user confirms both work after flashing the main ATtiny HEX, 2026-11-28.
  Standard RX no longer depends on the startup-ACK confirmation flag.
- [x] Wheel negotiation and input hardware-accepted on both current CPUs,
  2026-11-28: D0=1F, D1=F4, D2=FA, D3=00 and D9=03. The transcript shows
  positive/negative wheel events, movement and right/left/middle press/release.
  Initial RX=000A/edges=006E and later RX=00B2/edges=07A6 each contain exactly
  eleven receive edges per assembled byte. Accepted image:
  `input_adapter_attiny861a.hex` (3,924 flash bytes), promoted byte-for-byte
  from the tested wheel_txfix image. The TX fix
  sets bits during clock-low and returns RX ownership at ACK-low; the saved old
  transmitter fails the same device-side signal test.
- [x] Both-CPU acceptance confirmed by the user after flashing the main image.
  Wheel support is now the main/default build;
  `ATTINY_MOUSE_WHEEL=0` selects the standard-only alternative.
- [ ] Confirm repeated VERA reads on both CPUs: user-reported bytes are
  `56 30 9C 01`, numerically 48.156.1. Exact firmware identity remains open
  because the minor byte differs from inspected upstream 48.0.1.
- [x] Z80 RTC detection restored, 2026-11-28: user reports RTC working again
  after inspecting the wiring and suspects the PB1 SDA-drive and PC2 SDA-sense
  wires had been swapped. Cause is suspected, not independently confirmed.
  Correct roles: PB1 drives the 74LS07 input; PC2 senses the actual SDA bus.
  RTC software is unchanged. Only Z80 currently has an RTC attached; current
  6502 absence is expected. This closes the detection report without implying
  fresh battery-retention or FAT timestamp regression tests were performed.
## Editor precursor

- [x] Initial VI.COM: a small vi-like modal ASCII editor, potentially preceding EDIT.COM.
  Start with normal/insert modes, Escape, h/j/k/l, basic insert/delete and
  :w/:q/:q!/:wq with dirty-buffer protection for one 8.3 file. Share a bounded
  source buffer/file backend with EDIT; measure both CPU budgets before choosing
  the document limit.
  The initial implementation now provides these commands on both CPU builds,
  with a reusable 32,767-byte gap buffer, three RAM banks/two catalog slots,
  VERA/ANSI views and the shared checked FAT writer. See [VI.md](../../apps/VI.md) for
  deployment, keys and the hardware acceptance procedure. The user accepts the
  edit/save/run workflow and the typing improvement; the tested physical CPU
  was not specified. Both-CPU guest checks pass. This completes the agreed
  initial VI scope, not standalone EDIT.COM or every possible vi feature.

## In-system device programming investigation

- [x] Quick feasibility assessment of programming the ATtiny, GALs and memory CPLD in situ from an
  application on each current CPU system (6502 and Z80), avoiding chip removal.
  Reuse a portable app-level contract with platform GPIO backends where feasible.
  See [IN_SYSTEM_PROGRAMMING.md](../../hardware/IN_SYSTEM_PROGRAMMING.md): ATtiny app-driven
  ISP is feasible after reset/routing changes. The user confirms an existing
  CPLD JTAG header and retains it; no CPU-driven CPLD or on-board GAL programmer
  is planned. Their proposed helper/fixture work is removed from the active scope.
- [x] Document ATtiny requirements: routing alternatives, independent reset,
  shared-pin ownership, recovery ISP access and read-only-before-write milestones.
- [ ] Deferred ATtiny implementation: select hardware, prototype readback, then
  add prevalidated HEX programming/verification and test both CPUs. See the
  detailed checklist in IN_SYSTEM_PROGRAMMING.md; do not change wiring or the
  accepted firmware pin map as part of this documentation review.

## Planned software sequence

Historical 2026-11-28 promotion: `make test_input` passed both profiles and TX
checks. At that checkpoint the default wheel HEX matched the accepted image:
`F2ACA49029403A7AB7E53A1DD595DD7C0C061960EB3C7DF0B610854DFDE9DA8D`.
Four superseded diagnostic HEX copies were removed after the match. The main
HEX is the only remaining HEX under output/attiny. Standard-only builds remain
available with ATTINY_MOUSE_WHEEL=0; physical acceptance now covers both CPUs.
Later input recovery changed the image; use the current firmware README/build,
not this historical promotion hash, to identify what to deploy.

1. Reconcile this index and stale status statements.
2. Implement wheel-mouse firmware, transport, diagnostics and tests.
3. Complete the bounded cooperative Ctrl-C software follow-up.
4. Implement reusable app-linked capabilities, input, timing and graphics services.
5. Consume those services in BASIC, EDIT and the first complete game.

Emulator feature development remains paused; existing builds may test guests.

## Current implementation checkpoint

- Step 1 complete: completion boundaries and stale BASIC/emulator/input/Ctrl-C
  status reconciled. Historical design checklists are explicitly distinguished.
- Step 2 complete: wheel negotiation/decoding, resident event admission, INPUT
  diagnostics and production firmware tests, with user hardware acceptance on
  both Z80 and 6502 after flashing the main image. Matching firmware also adds
  raw held-key events and overflow notification for step 4.
- Step 3 complete, 2026-11-28: user accepts the focused Ctrl-C examples on both
  CPUs, including serial/PS2 delivery, TYPE/HEXDUMP/procedural-VERA cancellation,
  shell/display recovery and a fresh SD-reading launch. Production-entry cleanup
  tests also pass on both compilers. See the accepted checklist in
  [CTRL_C_PLAN.md](../CTRL_C_PLAN.md#close-the-current-follow-up-milestone).
  Exact latency/adverse-I/O stress and future app adoption are separate follow-ups.
- Step 4 initial shared slice implemented and consumed by GAME: declared board
  capabilities, retained input/actions, bounded frame polling, protected display
  cleanup, raw PSG control and optional UART-only debug output. See
  [APP_MEDIA.md](../../sdk/APP_MEDIA.md) for contracts, limits and test commands.
  Follow-up shared-input slice: GAME now uses common action mapping for held
  keyboard/SNES and serial impulses, mouse/wheel controls and safe bounded
  coordinates. Input-loss status is explicit and releases stale controls.
  User reports the updated controls work overall on both physical CPUs,
  2026-11-28. Mouse motion is somewhat choppy, and single keyboard presses work
  better on 6502 than Z80. The subsequent responsiveness revision is accepted
  below, with further tuning deferred.
- Step 5 BASIC bindings implemented: DEVICE, INKEY$, POLL, STICK/STRIG/MOUSE,
  FRAME, SCREEN/CLS/COLOR/PSET/LINE/CIRCLE/PALETTE and SOUND/MUTE consume the
  shared C services. CAPS.BAS, CONTROLS.BAS and MEDIA.BAS demonstrate them.
  BASIC input recovery is hardware-accepted on both CPUs. Full physical media/
  audio and worst-case timing/stack coverage are separate checks. Graphical PRINT/LOCATE,
  further sprite/resource formats, PCM/music, standalone EDIT and the complete game remain
  separate feature slices.

## BASIC shared-service layout

The complete eight-file BASIC packages and CAPS/CONTROLS/MEDIA examples are
staged under `output/sd/6502` and `output/sd/z80`, together with rebuilt GAME
binaries. Both-CPU guest services and module-fault checks, host language tests,
shared media/control regressions and memory validation pass. Staged resident
SYSTEM.BIN hashes match the builds; this update requires no ROM or ATtiny flash.
Input recovery is accepted on both physical CPUs. Preserve separate evidence
for audible audio, full media/transfer coverage and measured physical latency.

The app-private package now has eight matching files. BASICCTL owns lifecycle,
request scheduling and reporting; BASICDEV owns media state/operations. NEXT
stays in the engine; GOSUB/RETURN execute through BASICIO. The fixed frontend
keeps event/character queues and callbacks. Engine storage callbacks are rebound
on both submit and resume after every overlay switch.

Source remains 32,767 bytes, strings remain 255 bytes, and the 512-byte stack
gate and public OS ABI are unchanged. Both source objects reserve two extra banks
each for private state and validated module caches; the same four catalog
slots suffice. Peak source/array/string use is 14 of 24 app banks. Module copies
reuse fixed 64-byte I/O scratch; saved text, values and mail remain separate.
See [APP_OVERLAYS.md](../../sdk/APP_OVERLAYS.md) for cache offsets and measured regions.

The input/frame/graphics/audio backend has both-compiler tests for bounds,
normal cleanup, Ctrl-C, missing VSYNC and failed saved-state transfers. Core
sim65/native fixtures and guest storage/flow/module-fault checks are retained.
Both guests pass polled SNES/mouse/wheel input, INKEY$, input-loss recovery,
bitmap rendering, sound cleanup, Ctrl-C and subsequent edit/run recovery.
Missing/corrupt control/device modules and existing module-fault checks pass.
Physical verification remains required and is not implied by emulator results.

## Completion criteria

| Area | Required milestone | Separate follow-ups |
| --- | --- | --- |
| 1. BASIC | Documented portable language profile, numeric behavior, shared device bindings, examples, cleanup tests and both-CPU hardware acceptance | Structured-language expansion, dialect emulation and larger/dynamic strings |
| 2. Shared services | App-linked capabilities, retained input, bounded timing and graphics/audio cleanup, consumed by an existing app, with both-CPU size/test evidence | More profiles/APIs only for demonstrated consumers |
| 3. Complete game | Five-level original brick breaker, three controls, menus, effects/mute, model tests, assets, cleanup and physical acceptance | Second game, persistent scores, multiplayer, level editor |
| 4. EDIT | One 8.3 ASCII file, VERA UI, keyboard editing, dirty state, full save, 64 KiB banked limit, clean return | Multiple buffers, larger files, search, IDE |
| 5. VERA | Firmware observations, confirmed audio path, both-CPU procedure, disposition of retained transfer faults | Fast streaming and deeper graphics demos |
| 6. Ctrl-C | TYPE/HEXDUMP and long VERA checkpoints, defined cleanup, automated interruption/failure tests, reproducible physical stress/latency checks | Mid-file COPY/MOVE cancellation, shell Ctrl-C, rollback, asynchronous termination |
| 7. Filesystem/shell | Separate milestones for errors, write handles and command options | LFN, random writes/truncate, automatic media changes, more drives, batch/redirection/pipes, compatibility shims |
| 8. Memory/build/portability | Preserve gates/reserve; measured portability/refactor milestone before each port | Continuous maintenance never permanently completes; new loaders/caches require their own measured proposal |
| 9. Wheel input | Wheel negotiation with standard fallback, decoding/transport, diagnostics and firmware/host tests | Explicit physical mouse/board acceptance; hotplug, layouts and other protocols |
| 10. Emulator | Resume only on request; PAUSED.md and ACCURACY.md define remaining features/evidence | Functional boot exists; full timing accuracy remains open |
| 11. Hardware/ports/IRQs | Separate backplane, per-CPU and interrupt milestones with existing acceptance plans | This multi-project area is not one quick task |

## Reconciled completed baseline

- Both CPUs: staged boot, data banking, RTC/FAT timestamps, shell editing,
  serial/adapter app events, GAME verification and COPY/MOVE file-boundary
  cancellation have accepted hardware baseline notes.
- BASIC: direct/numbered execution, ASCII SAVE/LOAD, banked source, FOR/GOSUB,
  integer INPUT/DATA/arrays, scalar strings/functions, string comparisons/arrays
  and MID$ assignment exist. Shared input/frame/bitmap/PSG bindings and caches
  are implemented; input recovery is accepted on both physical CPUs. General
  BASIC speed, broader language work and stack/timing measurements remain open.
- Emulator: both CPU boots, initial devices, desktop/settings, graphics/audio
  models and polling diagnostics exist; older skeleton/boot checklists are
  historical. Feature work remains paused.
- Resident non-console adapter events already exist through input_poll.

## Evidence policy

Completed-plan organization, 2026-11-28: 6502 minimal bring-up, ATtiny input
adapter, keyboard interface, SNES wiring and the now-restored RTC plan moved to
[docs/completed/](../README.md), with inbound links updated. In-system programming is a separate new
investigation and does not reopen the delivered adapter-input milestone.

2026-11-28 software validation: `make test`, the added both-compiler
TYPE/HEXDUMP/VERA cleanup cases, `make attiny_input_adapter`, full 6502/Z80
builds and memory validation pass. Staged SD trees are regenerated. Current
resident images at that checkpoint were 31,685 bytes (6502: 315 bytes reserve) and 26,376 bytes
(Z80: 3,072 bytes sector-rounded reserve). The wheel event validator adds
4/7 resident bytes respectively; shared media services stay app-linked.
After shared-input and responsiveness changes, GAME images are 9,631/8,160 bytes (6502/Z80);
resident image hashes remain unchanged. The AVR flash image is 3,924 of 8,192 bytes.
The shared-input follow-up passes both-compiler media/control suites, both GAME
builds, memory validation, all 11 native host tests and both-CPU guest checks
for mouse/wheel, held-key release and input-loss recovery. Updated GAME.COM
files are staged under output/sd. User reports overall functional acceptance
on both physical CPUs, 2026-11-28, with the responsiveness qualifications below.
Both staged images pass unchanged-ROM shell, DIR, DATE and BANK VERIFY checks,
plus VERA diagnostics and GAME /verify input/display/cleanup acceptance at
simulated 10 MHz. Initial GAME frame hashes match across CPUs; read-only SD
bases remain unchanged. The boot smoke fixture now derives its root-entry
expectation from staging instead of assuming five entries (BASIC adds a sixth).
No emulator device features were resumed; desktop smoke's separate fixed-count
limitation remains in the paused backlog.

## Accepted input recovery

The intermediate input/responsiveness investigations and then-pending hardware
requests are archived in [INPUT_RECOVERY_LOG.md](../INPUT_RECOVERY_LOG.md).
Final input recovery is accepted on both physical CPUs: host-edge servicing,
motion retention and PS/2 integrity/recovery resolve the reported freezes,
overflows and false wheel events. This closes that investigation, not BASIC's
ongoing general performance/memory work or every peripheral timing question.
## BASIC handoff to the editor workstream

Both-CPU input acceptance closes the current BASIC input investigation. The
release Z80 frontend is rebuilt without InputDiagnostics and staged: payload
3658 bytes, BSS 686, end $3DF8. Optional diagnostic source remains available for
future troubleshooting but adds no logging to normal builds. Firmware receive
validation/recovery remains production behavior. Graphical PRINT/LOCATE, further sprite/resource formats,
extended audio and broader BASIC language work remain separate future slices.
The subsequent VI.COM deliverable below now supplies the reusable bounded ASCII
buffer, normal/insert modes, movement/deletion, save/quit and dirty protection.

## VI.COM initial implementation

Implemented the first modal ASCII editor for both CPUs; see [VI.md](../../apps/VI.md).
The reusable gap buffer holds 32,767 bytes in two banks; a third bank caches
the checked editor overlay so a failed FAT save can resume without rereading
editor code from SD. The fixed context uses two catalog slots overall and
keeps all bank-transfer buffers below $4000. VERA and ANSI serial share a
78x24 view. Normal/insert modes, movement, insertion/deletion, :w/:q/:q!/:wq
and dirty-state protection are present. Undo/search/save-as remain future work.

Both-compiler model fixtures pass capacity, bank-boundary, randomized gap edits
and storage-failure checks. Both-CPU ROM-to-shell guest scenarios pass creating
and running a BASIC program, reopening/saving, discarding changes, CRLF loading,
binary/oversized-file rejection, missing writer recovery, corrupt editor rejection
and catalog exhaustion without releasing existing objects. Both memory gates
pass. File loading uses a 512-byte fixed buffer after the smaller read size
exceeded the Z80 oversized-file test budget. The BASIC frontend builds remain
unchanged after extracting shared overlay build checks; FWRITE is byte-identical.

Matching VI.COM/VI.OVL/FWRITE.OVL and release BASIC.COM are staged in both SD
trees. No new ROM, SYSTEM.BIN or ATtiny update is needed for VI. Hardware
acceptance of this editor is pending; the BASIC/input work was committed as
35c7078 before starting the editor. VI changes remain local for hardware review.

## VI typing responsiveness follow-up

The user accepts the initial edit/save/run steps but reports very slow typing
(CPU not specified). The editor repainted all 22 document rows after every
insertion. Same-line edits now refresh their line; a shadow view emits changed
runs only, including status/command rows. Structural edits and viewport changes
retain full affected-row rendering. The extra 1896 bytes belong to the editor
overlay's BSS; the three-bank/two-object allocation is unchanged.

In the 16-character, 10 MHz guest workload, cycles fall from 306,932,000 to
7,282,000 on 6502 and 402,648,000 to 6,847,000 on Z80. Serial bytes fall from
32,895 to 679 on either CPU. These are simulated measurements; physical typing
confirmation remains pending. See [VI.md](../../apps/VI.md) for the bounds and retest.

Both-CPU guest checks pass the bounded typing workload, VERA cell contents,
line splitting/merging and horizontal scroll/reset, plus the existing normal
edit/save/run, missing-writer, corrupt-overlay and catalog-exhaustion scenarios.
Both memory gates pass. Matching VI.COM and VI.OVL are staged in both SD trees;
replace both files together. The writer, BASIC and firmware are unchanged by
this responsiveness revision.

## Accepted VI handoff and next BASIC work

The user reports the typing revision is much better after accepting the initial
edit/save/run steps. Initial VI is complete for the agreed scope; undo, search,
save-as and other extensions remain optional follow-ups. The user's physical
CPU was not specified, so this does not claim a separate full hardware matrix.
Both-CPU guest, rendering/performance and memory results above remain valid.

BASIC's current shared input/frame/bitmap/PSG bindings and the standalone
VI/save/shell/BASIC workflow are delivered. The larger general-purpose BASIC
plan is not complete: real arithmetic/math, further array/file-language features,
graphical PRINT/LOCATE, sprites and higher-level audio remain separate slices.
Inline/nested IF/THEN/ELSE and bounded graphics TEXT are implemented with examples
and both-compiler/both-CPU guest checks. TEXT uses the same renderer as C TEXTDEMO.
The user reports all supplied BRANCH.BAS, TEXT.BAS and TEXTDEMO hardware smoke
steps worked (2026-11-29). See basic/BASIC_REFERENCE.md for syntax and limits and
basic/BASIC_PLAN.md for the performance measurements. Loading/copying and memory
reduction remain ongoing work.
