# Historical backlog before selection review

Snapshot of source d9d9b677b0d976c874329b0ff2ca4d942aebf10b, 2026-12-24. This preserves earlier detail and accepted chronology; it is not an active work queue. Use [NEXT_WORK](../../NEXT_WORK.md) for current choices. Old pending wording does not reopen completed acceptance.

# Next work

Updated 2026-12-24. This is the **single project-level ordered backlog**.
[WORK_STATUS](../../WORK_STATUS.md) records accepted behavior and pending checks;
[ROADMAP](../../ROADMAP.md) explains longer-term direction. Domain plans specify
features, not a second competing project queue. Historical progress logs are
[archived](README.md); old pending items do not reopen acceptance.

## Emulator phase closed

Accepted as good enough for current 6502/Z80 development and existing VGA
workloads by user direction, 2026-12-23. Emulator work is done for now and is
removed from the active completion queue. The observed Z80 VERA read limitation
remains documented in its compatibility profile; diagnosing its cause is not
a prerequisite for this acceptance. Composite/interlace, tighter physical
timing and other recorded accuracy limits are deferred, not completion blockers.
[Acceptance and evidence](../../../emulator/docs/WORK_STATUS.md).

New hardware, CPUs, system/platform changes and firmware protocols must include
the corresponding emulator support or an explicit linked follow-up. Reopen
existing emulator work for a concrete regression, changed hardware behavior or
a selected feature that needs an unsupported capability.

## Remaining work items

### Active sequence selected by the user, 2026-12-23

1. Completed: reorganize application sources to mirror OS/UTILS/GAMES/DIAG output folders,
   with shared app-linked code in COMMON. Move recent VERA diagnostics and
   benchmarks to DIAG on both source and staged cards; update build, lookup,
   staging and maintenance references and preserve app binary behavior.
2. Software and deployed physical checks passed: filesystem/shell (original item **4**), safe cancellation and
   shared write/append/random-write services first. The user explicitly keeps
   batch files and pipes deferred for this work.
3. Available-source follow-up complete; external facts pending: provenance (original item **9**), source/import and
   permission evidence; retain concrete external blockers without inventing
   rights or repeating the completed general audit. No upstream messages are
   authorized by this selection.
   [Follow-up and exact closure conditions](../../audit/PROVENANCE_PENDING.md).
4. Accepted on both physical boards: editor extensions (original item **3**), mouse wheel, dragging and clickable
   dialog buttons, plus extended-character EDIT presentation closer to DOS
   EDIT. Preserve shared VI/EDIT behavior, text-file bytes and input recovery.
5. Software complete; full final suite and physical serial checks passed,
   VERA appearance and physical mouse controls accepted on both boards:
   EDIT's DOS appearance from the supplied
   [main window](https://www.chaoscontrol.org/static/images/dos-vm-running-autoexecbat.png),
   [Open dialog](https://chortle.ccsu.edu/QBasic/AppendixB/020Bopen.gif) and
   [Save dialog](https://i.ytimg.com/vi/G6eI6q4ZUmw/maxresdefault.jpg): framed blue
   document, filename title, one bottom status bar and larger gray dialogs.
   VI remains plain, lightweight and driven by VI keyboard controls; its wheel
   behavior and GUI picker binding have been removed. The visual refinement
   forms one related code/documentation/deployment batch. User feedback selected
   faster Open-dialog/list redraws and a persistent system-wide wheel-direction
   preference. Both follow-ups are accepted on both boards: changed-file CRCs,
   clipped serial redraws and user speed/inversion/reboot-persistence feedback.
   [Redraw evidence](../apps/EDIT_DIALOG_PERF_20261224.md).
   That physical run exposed a separate nonroot VI/EDIT filename bug.
   [Its correction](../apps/EDITOR_CWD_PATHS_20261224.md) passes final editor/browser/model
   checks and both-board changed-file CRC/nonroot load-save checks. The editor
   sequence is complete; move to the copyright/licensing work below.
6. Determine the copyright ownership and licensing policy for project code,
   then add appropriate headers across source files. Inventory original,
   generated and third-party files first; preserve existing notices and terms,
   and identify missing ownership facts rather than assigning unsupported
   rights. Record the proposed policy before applying headers throughout.

Commit each validated batch and continue in this order. Group related code and
documentation changes into coherent commits; minor related documentation edits
do not need separate commits. Use targeted checks
during implementation and the full suite at final acceptance. Existing emulator
acceptance stays closed except for integration needed by these app changes.

### Other recorded choices

These are the remaining choices in project order. Existing acceptance checks
are distinguished from optional extensions; this list does not authorize every
deferred feature or reopen already accepted work.

1. **RAYCAST campaign acceptance:** finish the physical three-zone playthrough,
   control/readability/difficulty review and applicable audio feedback.
   Software/lifecycle/performance batches are already accepted.
2. **BRICKRUN release readiness:** choose the next bounded pacing target, then
   address remaining scheduling/render work if needed; finish difficulty,
   serve-angle, lives and all-layout play review.
3. **Filesystem and shell extensions:** cancellable copies and shared
   write/append/range-write services are implemented. Batch files, pipes and
   BASIC file-write bindings remain deferred; deployed filesystem physical checks pass.
4. **BASIC extensions:** choose a bounded language slice from the domain plan:
   file writes, richer graphics/formatting, arrays, real math, structured
   execution or LCD/RTC bindings. The integer milestone is already accepted.
5. **MODPLAY/media extensions:** optional playlists, browsing during playback,
   additional effects or large-file streaming. Tracker/background audio require
   separate resource and ownership budgets.
6. **Hardware and processor ports:** stage 6809, then 8088, with later 8086/68000
   choices; define backplane/interrupt wiring and software gates. Include
   emulator parity with each selected hardware/platform addition.
7. **ATtiny in-system programming:** establish reset/routing hardware and a
   recovery plan before implementation; retain the existing CPLD JTAG route.
8. **Remaining provenance facts:** obtain missing source/import/permission
   records. The completed audit is not another implementation or hash-review task.

Details and existing scope links follow. The original game acceptance items
remain pending human feedback; they do not precede the newly selected sequence.

## Game checkpoints and manual acceptance

User-requested first-person game work (2026-12-07): the bounded
[BOS BREACH / RAYCAST](../../games/RAYCAST.md) prototype is implemented and validated
in both emulators, with actual guest screenshots and control/memory evidence.
The user reports the initial game functioning on both boards (2026-12-08).
The user reports improved redraw and that the native-helper batch looks better.
The selected follow-up (items 1-3) is implemented: faster column composition,
independent finer turning, brief hit reactions and directional damage/impact
feedback. Both-emulator model, lifecycle, sustained-input, audio, stack and
missing/corrupt-module checks pass. The user reports that it looks nice and runs
better on 65C02. The subsequent equivalent-output performance pass is complete
on both emulators. The user reports Z80 still slow and selected all four native
follow-ups: foreground composition, fused Z80 casting, bounded projection and
four-byte 65C02 transfers. The user reports that matching batch works better on
Z80 and is almost playable on 65C02. The selected fused 65C02 casting, exact
per-angle reuse, paired VERA stripe writes and faster wall fills are implemented
as one batch. The user reports that it is looking good and selected faster
turning, center-first drawing and responsive mode. All three now pass both CPU
emulator suites, including the 80/40/40R input matrix and pixel comparisons.
The user then authorized starting all fourteen areas in the
[remaining optimization inventory](../../games/RAYCAST_OPTIMIZATION.md). The
[first inventory pass](../../games/RAYCAST_INVENTORY_PASS.md) implements sampled-row
composition, validity-only Z80 invalidation, exact reciprocal and batch VERA
setup changes, recovers memory and adds phase/traffic/scene measurements.
Both CPU emulator suites pass; a slower per-unit compiler experiment is rejected.
The user installed the staged GAMES folders on both boards. COM3 is 6502,
COM4 Z80; both revision-8 serial lifecycle checks pass with matching staged
COM sizes/overlay headers and Q/Ctrl-C returns. Both are left at root prompts.
The user reports both updated systems work fine, with Z80 still substantially
slower and 40R possibly slower than 40 on a quick comparison. The subsequent
[same-scene board benchmark](../../games/RAYCAST_BOARD_BENCH.md) now passes on both:
40R cuts fixed render time about 8.7% / 10.5% (6502/Z80), but 6502's paced
picture rate barely changes. Z80 renders 18 versus 16 pictures for the same
32 commands, while taking slightly longer overall. Both boards return to root
prompts. Next candidates should target Z80 rendering and presentation/command
pacing, keeping render throughput separate from turn duration and using this
diagnostic to judge changes. Separate heard-audio acceptance is unconfirmed.
The subsequent [Z80 wall/coverage/arithmetic pass](../../games/RAYCAST_Z80_SPANS.md)
is implemented and measured on COM4: fixed-sequence render time improves about
7.8% in 40 and 6.7% in 40R; paced pictures increase from 16/18 to 17/19 for the
same 32 commands, without drops. The updated Z80 folder is installed and the
board returned to root. Normal pixels match; the 6502 package is unchanged.
The next authorized [address/bookkeeping/pacing pass](../../games/RAYCAST_Z80_ADDRESS.md)
is also complete and installed on COM4: render time drops to 177.2/159.4 ms in
40/40R, and paced pictures rise to 18/20 for the same 32 commands. Ready-command
processing shortens the sequence without changing the 10 Hz sampler; all held
input/fault/cleanup checks pass and the board returns to root. BSS gate headroom
is now 150 bytes. The subsequent [exact-height/ray-math pass](../../games/RAYCAST_Z80_HEIGHT.md)
is installed and measured too: physical render times are 174.5/156.9 ms in
40/40R, with 19/21 pictures for the same 32-command benchmark. Finite turn
completion takes longer because it includes another picture; presentation
latency measurements are mixed. Walking/near-wall emulator gains are larger
than the roughly 1.5% fixed-sequence gain. Tests retain exact pixels, stable
release and zero drops; the board returns to root. BSS headroom is now 147 bytes.
The [projection/page-fill batch](../../games/RAYCAST_Z80_BATCH.md) is installed/validated,
combining native ratio math with aligned dense/even RAM fills. The emulator shows
about 1.4%/1.3% lower fixed 40/40R render time with exact output. COM4 confirms
about 1.0%/1.2%, to 172.69/155.04 ms, with unchanged 19/21 paced pictures, zero
drops and a root-prompt return. No further SD update is needed for this batch.
Recent
physical fixed windows agree closely with the unchanged 10 MHz emulator; paced
latency and broader device accuracy remain separate claims.
The next [traversal/seam/reciprocal batch](../../games/RAYCAST_Z80_CORE.md) is tested
and staged. The selected combination reduces fixed emulator 40/40R render time
about 4.5%/4.8%, with exact pixels and 20/22 rather than 19/21 paced pictures.
Warm walking and all scene maxima improve. The user installed GAMES; COM4 confirms 4.5%/4.8% lower fixed render time, 20/22 paced pictures, zero drops and root return. Next authorized work: actor preparation and bounded row transfers, batched before the next hardware handoff.
The [actor/bounded-row batch](../../games/RAYCAST_Z80_ROWS.md) is installed and
validated on COM4: fixed emulator 40/40R render gains are about 0.6%, with 2..4% open-scene
gains, essentially unchanged near-wall costs and exact output. Unrestricted row
transfers regressed 40R and were narrowed to an 80-source-row limit; the slow C
backend fails the paced zero-drop gate and remains a reference only. The physical
comparison passes: 163.50/146.84 ms fixed rendering, 20/22 paced
pictures, no drops and root return.
That selection left only 106 benchmark bytes before its initialized-image limit;
engine headroom remained 942 bytes, prompting the next code-recovery pass.
The [code/frame-ray batch](../../games/RAYCAST_Z80_TIGHT.md) is installed and passes
COM4 validation: 162.49/145.24 ms fixed rendering, 20/22 paced pictures, no drops
and root return. It recovered 73 bytes.
The [dispatch/transfer batch](../../games/RAYCAST_Z80_DISPATCH.md) is installed
and physically validated: 158.76/142.34 ms fixed rendering, about 2.3%/2.0%
faster than its predecessor, 21/23 paced pictures, zero drops and root return.
The [foreground/cast setup batch](../../games/RAYCAST_Z80_SETUP.md) is installed
and physically validated on COM4 at 157.25/140.88 ms fixed work, 21/23 paced
pictures, zero drops and root return.
The [combined CPU pass](../../games/RAYCAST_PORTABLE_BATCH.md), 2026-12-10, is
installed and passes the automatic comparison on COM3/COM4. Physical fixed
40/40R means are 85.57/76.08 ms on 6502 and 148.01/131.58 ms on Z80, within
0.6% of the unchanged emulator profiles. Both boards have zero drops, matching
pose/health and root return. Paced pictures are 32/32 on 6502 and 23/25 on Z80;
the emulator's Z80 40 count is 22, so paced behavior remains a separate result.
Emulator fixed-work gains are 4.2%/6.0% on 6502 and 5.6%/6.4% on Z80; all nine
scene maxima improve on each CPU. Pixels and overlays remain identical. Portable
and native changes were trialled across CPUs, with slower/oversized experiments
rejected and coupled assembly grouped behind independent backend guards.
The 6502 leaves one byte before its 512-byte stack reserve; Z80 benchmark image
headroom is 77 bytes. Further additions require space recovery. No further SD
update or hardware repeat is pending for this selection.
The [space/render/input pass](../../games/RAYCAST_REFINEMENT.md)
batches 6502 scratch reuse and sampled transfer changes, Z80 wall-buffer reuse,
and earlier queued fire/use handling. The combined COM3/COM4 comparison now
passes: all trials complete, zero drops, matching pose/health and root return.
Fixed windows agree with the emulator within 0.5%.
The following [remaining performance/memory pass](../../games/RAYCAST_FINISH.md) is
physically validated on both CPUs. All fourteen inventory areas have
a recorded disposition; measured regressions and memory failures are rejected.
The combined COM3/COM4 comparison passes with zero drops and root return;
fixed timings agree with the emulator within 0.23%. The user-authorized
[three-zone campaign/control update](../../games/RAYCAST_CAMPAIGN.md) is now staged
for both CPUs and installed by the user. Both boards pass the combined physical
serial lifecycle checks and are back at root prompts. A complete hardware
campaign playthrough and subjective difficulty/readability feedback remain
manual acceptance work.
No further performance candidate is selected from this pass.
Protocol/quality/renderer redesigns are separate
possible projects, not unchecked prerequisites to feature work.
[Results and handoff](../../games/RAYCAST_RESPONSIVE.md). This is an original raycaster,
not a Doom engine port.

BRICKRUN release readiness: phase profiling and the first measured rendering/
compiler pass are complete on both emulated CPUs, with unchanged state/pixels
and bounded no-catch-up behavior. [Results and limits](../games/BRICKRUN_PACING.md).
Choose the next timing goal explicitly: heavy combined probes still take 42/58 ms
of work at 10 MHz. Strict wall-clock pacing needs further input/render scheduling
work; difficulty, serve angles, lives and all-layout play review remain separate.
[Remaining game boundary](../../games/BRICKRUN.md). No hardware repeat is pending for
the equivalent-output optimization batch.

The shared file picker and redraw follow-up are complete and accepted by user
report, 2026-12-06. No hardware repeat remains pending.
[Archived scope and evidence](../sdk/FILE_PICKER.md). Playlists and browsing
during playback remain separate work.

## Accepted preceding sequence

1. **BENCH counter limits and documentation reconciliation:** complete and automatically validated on both CPUs; committed as `f1e1ee9` before MODPLAY.
   [Contract and evidence](../../performance/BENCH.md). No new hardware test required.
2. **MODPLAY interactive controls:** complete; scoped hardware checks passed on
   both boards, 2026-12-06. [Archived evidence](../audio/MODPLAY_CONTROLS.md).
   Playlists, new effects, tracker editing and streaming are separate work.
3. **Generic game-defined settings:** complete; both-system hardware acceptance
   closes the schema/discovery, stable-ID save and distinct-consumer batch,
   2026-12-06. [Archived evidence](../games/GAME_SETTINGS_SCHEMA.md).

The three items above, VI extensions and initial modeless EDIT workflows are
accepted by user report. [Editor evidence](../apps/EDITOR_FUNCTIONAL_WORKFLOWS.md).
DOS-style ASCII/ANSI EDIT, basic mouse menu/cursor support and shared VI
relocation/file transitions are accepted by user report, 2026-12-06.
[Archived editor evidence](../apps/EDITOR_GUI.md). This authorized batch
is complete; no editor hardware repeat is pending. Mouse wheel/dragging and
mouse-operated dialog buttons remain optional extensions. Select further work
from the bounded candidates below rather than reopening accepted workflows.

Shared serial Escape lookahead is complete and accepted on both boards,
2026-12-06. [Archived scope and evidence](../sdk/SERIAL_ESCAPE.md).

## Other bounded candidates

- Resolve the remaining source/license facts in [THIRD_PARTY](../../../THIRD_PARTY.md).
  The [2026-12-11 follow-up](../audit/PROVENANCE_REVIEW.md) completes available-source
  comparisons and maintenance reconciliation; missing permissions/import records
  have explicit closure conditions. Repeating the completed audit or hash checks
  cannot establish those facts.
- Common command-option helpers only when two consumers establish the same
  contract and linked size/timing demonstrate a benefit.
- Revisit specific VERA firmware/SPI questions only for new evidence or a
  selected hardware/software requirement; they do not reopen the accepted
  emulator phase. [Recorded boundaries](../../hardware/VERA_SPI_REVIEW.md).

## Larger deferred work

| Area | Remaining boundary |
| --- | --- |
| BASIC | Selected integer milestone and latest performance batch are accepted. Optional real math, multidimensional arrays, write/append, CONT, structured source, LCD/RTC bindings and richer formatting remain in the [domain backlog](../../basic/BASIC_NEXT_WORK.md). No new language expansion is authorized by routine optimization. |
| Native games | BRICKRUN and saved shared controls are accepted. Difficulty/release polish and a strict worst-case pacing contract remain separate work. GAME.COM is the diagnostic foundation, not the playable BRICKRUN. |
| Music | Additional MOD effects, playlists, tracker, oversized-file streaming and background game music need separate contracts/budgets. Standalone playback is already accepted. |
| Filesystem/shell | Safe mid-file cancellation, random/in-place writes, BASIC write channels and larger shell features remain separate. Batch files/pipes remain deferred. |
| Hardware/ports | Staged 6809, 8088/8086 and 68000 bring-up, backplane work and interrupts need their own software/wiring gates. Current systems remain polled. |
| ATtiny programming | Requirements documented; reset/routing hardware and a recovery plan are prerequisites. CPLD uses its existing JTAG header; on-board GAL programming is excluded. |
| Emulator | Done for now by user acceptance, 2026-12-23, for current 6502/Z80 VGA workloads. The Z80 read limitation and accuracy gaps are retained as known boundaries, not active completion tasks. New hardware/system/platform work must include emulator parity or a linked follow-up. See [acceptance/evidence](../../../emulator/docs/WORK_STATUS.md) and [accuracy limits](../../../emulator/docs/ACCURACY.md). |

## Standing work alongside delivery

Measure performance, code/RAM/stack/bank use and redundant copies with identified
before/after binaries. Reuse shared OS/SDK/build/test code where contracts agree;
retain independent oracles, CPU bus differences and documented tradeoffs.
Validate the smallest relevant scope, keep logs under output, and batch physical
checks. These are ongoing practices, not another unfinished all-code audit.
Revisit SIEVE on new CPUs, crystals or emulator timing changes; preserve prior
results. [Development rules](../../DEVELOPMENT.md), [SIEVE](../../performance/SIEVE.md).

## Accepted emulator checkpoints (reference only)

The following records the preceding implementation sequence, not an active
queue. User acceptance on 2026-12-23 closes this phase with the known limitations
above. Current evidence lives in emulator/docs/WORK_STATUS.md; historical
pending wording below does not create new completion prerequisites.

1. CPU relative branches, stack/control flow and bit operations: accepted.
2. Desktop serial terminal parsing and bounded scrollback: accepted.
3. Configurable host controller bindings and focus/hotplug edge handling: accepted.
4. Bounded LCD/RTC/SD protocol/failure review: accepted; full-device fidelity remains in step 6.
5. Debug/replay failure recovery and reproducible run manifests: accepted for
   the built-in scheduler contract; external scheduler callbacks remain excluded.
6. External vector integration, ATtiny861A pin fixture, VERA sprite cutoff and
   SD register review are implemented. Z80 flag history passes the pinned corpus
   and twelve physical SCF/CCF cases. Runtime AVR integration is implemented.
   The clocked audio pipeline passes the pinned RTL trace and both guests.
   Clocked VERA arbitration, renderers and VGA composition now pass independent
   RTL and both-guest comparisons. DATA prefetch and pending bus writes pass
   targeted timing/snapshot fixtures. The bounded SPI command review now includes
   CMD27 CSD programming/protection and negative-command coverage. Output modes/FX
   compatibility beyond the pinned rev4 VGA profile, installed-module identity
   and physical measurements remain pending separately.
7. Existing-profile software completion is accepted for the pinned rev4 VGA
   contract: both-guest, firmware/packet desktop, portable, sanitizer and
   extracted-package checks pass. No guest/card update is required. Future
   compatibility work needs an identified target; physical measurements remain
   pending as previously agreed. [Completion record](../../../emulator/docs/WORK_STATUS.md#existing-profile-software-completion-2026-12-23).
8. Installed-target compatibility: the full R48.156.1 image is identified and
   shared between boards by user-directed assumption. The [VERACOMP app and
   PC observation](../../hardware/VERA_COMPATIBILITY.md) are built/staged and pass
   targeted native, both-guest and PC checks. Two matching physical observations
   on 6502 now confirm DCSEL mask 7E, additional address flags, version 48.156.1
   and SPI masks 02/04; normal DIR still passes. The R48 bank/FX/audio/graphics
   contract and format-10 state migration now pass independent RTL and both
   actual guests. CLI/desktop use R48 by default; rev4 stays selectable and
   older snapshots restore it. RTC defaults match the installed boards.
   The guest SPI-mask fix passes production-driver explicit/Auto-TX and both
   guest boot checks. No further flash dump or speed work is required.
9. Physical follow-up: both updated SDK/card identities match by CRC32 and
   the 6502 FX comparison passes. The Z80 explicit-address C workload was sent
   through the existing DEBUG serial RAM loader, avoiding another card update.
   It confirms working write paths but absent FX read events; the named default
   Z80 board profile now matches those observations and both real guests.
   [Evidence and read-interface boundary](../../../emulator/docs/Z80_VERA_READS.md).
   VERAFX2 is staged for future normal-app use. Existing ROMs work; JP1 stays
   OPEN. Electrical/analog measurements and composite/interlace presentation
   remain separate boundaries; no further card update is needed for this check.
10. Actions follow-up: the Windows job passed tests/package acceptance but
    inherited exit code 1 from an expected rejection. The script now returns
    success explicitly and the Actions-style wrapper regression passes.
    Final MSVC 29/29 and GCC/Clang 31/31 suites, extracted CLI/desktop package
    acceptance and the actual Actions-style package entry now pass. Commits
    are local; the next push will allow GitHub confirmation. No repeated full
    runs or card update are needed for this documentation-only acceptance.

Firmware-identification follow-up: [VERADUMP and its PC receiver](../../hardware/VERA_FLASH_BACKUP.md)
are built and staged for both CPUs. Software tests cover read-only SPI,
retransmission/cancellation, restored SD operation and transfers beyond 64 KiB.
The first 4 KiB physical read on COM3 succeeded: JEDEC EF4015, 2 MiB capacity,
and a flash header explicitly identifying `VERA R48.156.1` (June 15, 2025).
Two independent 4 KiB reads match, including the host comparison check.
The full 2 MiB COM3 backup also passed file checksum and short-read prefix
checks, establishing 6502 physical acceptance. A second full capture at
115200 also passed comparison and independently checked SHA-256 against the
first; transfer-only time was 1910.876 seconds. The user now directs us to
assume the same full image on Z80; its captured first 4 KiB match. Do not
request another full Z80 dump as a prerequisite for emulator work.
No ROM/SYSTEM change is needed. Exact source-revision identification remains
open despite the confirmed image header and complete saved firmware.
The follow-up app/receiver can temporarily negotiate 57600/115200 and restore
the console divisor. The updated Z80 app completed a 4096-byte physical read
at 115200 on COM4 in 3.974 seconds, excluding the jumper wait; its independent
checksums match both 6502 short reads. A matching 38400 Z80 read completed in
4.036 seconds and passed comparison with the fast capture. The roughly 1.5%
timing difference from this single paired sample does not establish meaningful
acceleration. The user has ended speed work. The user reported
a possible stop during a full Z80 run; its cause remains unidentified and no
failed full-run artifact is present locally; it does not block the agreed
shared-image assumption. Resume installed-target compatibility work using
the identified binary and a bounded hardware/emulator register probe. See
[current execution](../../../emulator/docs/WORK_STATUS.md#installed-vera-target-follow-up-2026-12-23).
Fresh COM files must be installed
before using the new speed option. Transfer timing now excludes the unattended
JP1-restoration wait.
