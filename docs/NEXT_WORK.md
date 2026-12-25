# Next work

Updated 2026-12-24. This is the **single project-level backlog and selection menu**.
[WORK_STATUS](WORK_STATUS.md) owns accepted behavior; [ROADMAP](ROADMAP.md)
owns long-term direction. Domain plans describe scope, not competing queues.

## Current selection

The selected sequence **9 -> 2 -> 1 -> 8 is complete**: capacity/duplication
recovery, current-source provenance closure, GPLv3-only licensing/notices and
PC-to-SD serial upload. Application and script organization are also complete.
The owner accepts the Z80 stability follow-up as resolved for now after passing
UART/input/shell comparisons and a successful keyboard-only report; cause unknown,
with no production fix claimed. Reopen only on recurrence.

No next implementation milestone is selected. The recommended next bounded
software milestone is **4: BRICKRUN pacing and release readiness**. Physical
RAYCAST campaign review (3) can be done separately. Hardware items 11/12/13 stay
deferred; the user owns optional board construction and expects CPU/backplane
work (10) soon, without selecting port implementation yet. Menu numbers below
remain stable identifiers.

The completed capacity pass covers ROM/stage/resident/app/overlay baselines on both CPUs,
code/data/stack/bank costs, source/link duplication, dead or unnecessarily linked
work and measured native/C alternatives. Preserve behavior, private/public ABIs,
existing memory boundaries and independent test references. The active
[capacity record](performance/CAPACITY_RECOVERY_20261224.md) owns measurements
and candidate dispositions. New dependencies still require provenance review;
the applied licensing policy preserves retained component terms.

The capacity code batches, both full native builds and final software acceptance
are complete; the scoped SD handoff passes on both boards. Separate CPU ROM/font
programming and visual review remain pending.
Provenance follow-up now closes the five current-source exceptions through
owner-authorized licensed font replacements, retirement of the unused LCD
experiment and explicit SD reference sourcing. [Evidence](audit/PROVENANCE_CLOSURE_20261224.md).
GPLv3-only root/subfolder notices are applied; retained component terms remain.
Serial upload to SD (8) is software-accepted, including the final full root suite;
its scoped physical handoff is tracked in
[its physical follow-up](tools/SD_UPLOAD_PHYSICAL_20261224.md): corrected files
are installed and CRC-checked on both boards, both complete upload sequences
and scoped editor checks pass, and the initial Z80 SD I/O observation is retained
without a claimed root cause. The later
[Z80 stability follow-up](hardware/Z80_CONSOLE_STABILITY_20261224.md) is accepted
as resolved for now by the owner. Historical failures remain recorded; no further
reset, diagnostic capture or card update is requested for this milestone.
Hardware/port implementation stays deferred.

The selected application sequence is complete: source/DIAG organization,
cancellable filesystem operations and shared write services, available-source
provenance investigation, DOS-style EDIT, keyboard-only VI, clipped redraw,
global wheel inversion/persistence and the nonroot filename correction.
Software and scoped both-board acceptance are recorded in
[the completed handoff](completed/apps/APP_WORK_ACCEPTANCE_20261224.md).
Historical import limitations remain documented separately.

## Work-item status (original numbers retained)

| # | Area | Remaining scope | Kind / dependency |
| --- | --- | --- | --- |
| 1 | Copyright, licensing and notices | Complete: GPLv3-only for project-authored portions, copyright 2026 JR Endean, through root/subfolder notices. Retain third-party terms. | Owner-approved policy applied; bulk headers omitted. [Decision](audit/LICENSING_PROPOSAL_20261224.md). |
| 2 | Third-party provenance | Current-source exceptions closed through authorized replacements/retirement and explicit reference sourcing. Original historical import dates remain unrecovered. | [Closure evidence and retained terms](audit/PROVENANCE_CLOSURE_20261224.md). New ROM font needs physical visual acceptance. |
| 3 | RAYCAST campaign acceptance | Complete the physical three-zone playthrough, controls/readability/difficulty review and applicable heard-audio feedback. | Mostly manual acceptance; software, lifecycle and selected optimization work already pass. [Campaign](games/RAYCAST_CAMPAIGN.md). |
| 4 | BRICKRUN release readiness | Select a stricter worst-case pacing target, address scheduling/render cost if needed, review serve angles/lives/difficulty and all five layouts, and record release evidence. | Bounded software work plus physical play review. [Open boundary](games/BRICKRUN.md#still-open-before-the-complete-game-milestone-closes). |
| 5 | Shell and filesystem extensions | Batch files, pipes, richer history/completion and any process/stream abstraction. Current COPY/MOVE cancellation and shared write/append/range services are delivered. | Optional software designs; batch files/pipes remain deferred until selected. [Write contract](sdk/FILE_WRITE.md). |
| 6 | BASIC extensions | Choose a bounded slice: write/append channels, real math, multidimensional arrays, structured execution/source, richer text/sprite/asset bindings or LCD/RTC bindings. | Language semantics, memory budgets and change-specific fixtures. Existing integer milestone is complete. [Detailed choices](basic/BASIC_NEXT_WORK.md). |
| 7 | MODPLAY/media extensions | Playlists, browsing while playing, additional effects/formats, larger-file streaming, tracker editing or background game audio. | Separate playback/ownership/CPU budgets; current standalone player and controls are accepted. [Current limits](audio/MODPLAY.md). |
| 8 | PC-to-SD serial upload | Complete for the initial 0..65535-byte milestone: software and both-board functional checks pass, including CRC/retry/cancel and safe create/replace. The Z80 stability follow-up is resolved for now by owner acceptance. | [Usage](tools/SD_UPLOAD.md), [physical results](tools/SD_UPLOAD_PHYSICAL_20261224.md). Larger files and reconnect/resume are optional future slices. |
| 9 | Space/performance capacity | Current recovery/duplication pass is complete and passes software and scoped both-board SD checks. Separate ROM/font programming remains a hardware follow-up. Further placement changes belong to a selected feature. | 6502 SYSTEM image headroom is now 305 bytes, EDIT frontend 16 and ELIB 706, within unchanged regions. Both CPUs also reclaim utility and ROM workspace. [Measurements and hardware handoff](performance/CAPACITY_RECOVERY_20261224.md). |
| 10 | New CPU boards and backplane | 6809 first in the existing plan, then 8088; 8086/68000 follow chosen toolchain/ABI/addressing gates. Deliver wiring/PLD, startup/linker, ROM/system/syscalls, drivers and representative apps. | Large staged hardware/software projects; include emulator parity or an explicit linked follow-up. [Port direction](ROADMAP.md#additional-processor-ports). |
| 11 | Interrupt-driven I/O | Agree wiring and vectors, dispatch/acknowledgment, bounded handlers and buffering; start with a forced diagnostic source, then UART/input. | Hardware plus resident-space/reentrancy design. Current boards remain polled. Not a commitment to preemptive multitasking. [Plan](hardware/INTERRUPT_ARCHITECTURE.md). |
| 12 | ATtiny in-system programming | Resolve reset control and pin routing, exclusive GPIO ownership, image validation, diagnostics and external recovery before erase/program support. | Hardware prerequisites before implementation. Existing CPLD JTAG remains the update route; on-board GAL programming is excluded. [Requirements](hardware/IN_SYSTEM_PROGRAMMING.md). |
| 13 | Optional current-board hardware | Populate the 6502 RTC and audio amplifier if those capabilities are wanted. | Optional physical work; their absence is known and is not an unfinished current software acceptance gate. |
| 14 | Larger optional architecture | Explicit CP/M/DOS binary compatibility, richer settings/VRAM/tile/asset formats, or separately evaluated host-front-end technologies. | Future projects, not requirements for the accepted OS/emulator. [Roadmap](ROADMAP.md). |

Each broad row needs a bounded first milestone before implementation. For
example, BASIC file writes are a separate slice from real arithmetic; an entire
new CPU port is not one undivided change. Larger designs do not become authorized
simply by appearing in this review menu.

## Game checkpoints and manual acceptance

RAYCAST's selected optimization inventory and serial campaign/lifecycle checks
are complete. Remaining acceptance is the full physical campaign and subjective
review, not another automatic optimization pass. New levels/enemies/save games
or rendering redesigns are separate possible projects.

BRICKRUN's equivalent-output optimization and bounded hardening are complete.
Its stricter worst-case pacing and complete-game play/release review remain
separate. Existing mouse/control acceptance does not need repeating.

## Emulator phase closed

Accepted as good enough for current 6502/Z80 VGA development by user direction,
2026-12-23. The observed Z80 VERA read limitation is documented and modeled;
diagnosing its cause is not a prerequisite to this acceptance. Composite/interlace,
tighter physical timing and other electrical/analog limits remain deferred.
No new flash capture or baud-speed investigation is required.
[Acceptance and evidence](../emulator/docs/WORK_STATUS.md).

Reopen emulator work for a concrete regression or selected feature requiring
unsupported behavior. New CPUs, devices, platforms and firmware protocols need
corresponding emulator support or an explicit linked follow-up.

## Standing delivery rules

- Commit coherent validated batches, grouping related code and documentation.
- Run targeted/relevant checks per change; run the final acceptance sequence when
  the selected work is complete. Reuse unaffected passing evidence. Independent
  guest CPU groups may run in parallel with isolated artifacts; serialize shared
  compiler/output writers.
- Redraw only changed cells/regions; keep unchanged dialog/game chrome intact.
- Measure code/data/stack/banks and runtime on both affected CPUs before claiming
  an optimization or expanding a constrained component.
- Reuse shared OS/SDK/platform helpers where contracts match. Preserve independent
  test oracles, CPU-specific bus behavior and required third-party notices.
- C is the default. This selected capacity pass has explicit user authorization
  for measured native assembly; document its C baseline, benefit, ABI and tests.
  Other assembly work retains the approval rule in [DEVELOPMENT](DEVELOPMENT.md).
- Keep physical checks scoped to changed behavior/artifact CRCs; do not reopen
  accepted editor, game, emulator or audit suites because an old snapshot lists them.

Earlier detailed chronology is preserved in
[the pre-review snapshot](completed/planning/NEXT_WORK_REVIEW_BASELINE_20261224.md)
and subject reports. It is reference material, not a second backlog.
