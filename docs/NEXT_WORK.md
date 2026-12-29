# Next work

Updated 2026-12-28. This is the **single project-level backlog and selection menu**.
[WORK_STATUS](WORK_STATUS.md) owns accepted behavior; [ROADMAP](ROADMAP.md)
owns long-term direction. Domain plans describe scope, not competing queues.

## Current selection

The selected sequence **9 -> 2 -> 1 -> 8 is complete**: capacity/duplication
recovery, current-source provenance closure, GPLv3-only licensing/notices and
PC-to-SD serial upload. Application and script organization are also complete.
The owner accepts the Z80 stability follow-up as resolved for now after passing
UART/input/shell comparisons and a successful keyboard-only report; cause unknown,
with no production fix claimed. Reopen only on recurrence.

**4: BRICKRUN pacing and release readiness** is complete. The owner confirmed
[both-board gameplay and appearance](games/BRICKRUN_RELEASE.md) on 2026-12-28.
The owner also completed the RAYCAST campaign (3) using only the controller.

**6: BASIC** targets GW-BASIC 3.23 numbered ASCII source. Both emulators run
the [BASIC sample](../assets/basic/LEARN/GWDEMO.BAS) with long names and integer
types, indexed branches, loops and character LCD output. Both boards run the
format-28 interpreter with single precision, numeric matrices and bounded
sequential output. See the [compatibility gaps](basic/BASIC_NEXT_WORK.md).
The owner has completed #13 on a breadboard. Revisit #11 when the new PCBs and
interrupt routing are available. #12 is low priority. New CPU preparation (#10)
can proceed separately when selected. Item numbers remain stable.

The completed capacity pass covers ROM/stage/resident/app/overlay baselines on both CPUs,
code/data/stack/bank costs, source/link duplication, dead or unnecessarily linked
work and measured native/C alternatives. Preserve behavior, private/public ABIs,
existing memory boundaries and independent test references. The active
[capacity record](performance/CAPACITY_RECOVERY_20261224.md) owns measurements
and candidate dispositions. New dependencies still require provenance review;
the applied licensing policy preserves retained component terms.

The capacity code batches, both full native builds and final software acceptance
are complete; the scoped SD handoff passes on both boards. The owner confirmed the updated CPU ROMs, font and BASIC on both boards.
See [work status](WORK_STATUS.md#physical-rom-and-basic-confirmation).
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
| 2 | Third-party provenance | Current-source exceptions closed through authorized replacements/retirement and explicit reference sourcing. Original historical import dates remain unrecovered. | [Closure evidence and retained terms](audit/PROVENANCE_CLOSURE_20261224.md). Owner confirmed the new console font on both boards. |
| 3 | RAYCAST campaign acceptance | Complete. The owner reported a successful controller-only playthrough and confirmed X at the airlock. | Both boards passed serial lifecycle checks. [Campaign](games/RAYCAST_CAMPAIGN.md). |
| 4 | BRICKRUN release readiness | Complete. Both CPUs pass stricter sampled pacing gates and five-layout guest checks. The owner accepted the game on both boards. | [Release evidence](games/BRICKRUN_RELEASE.md). |
| 5 | Shell and filesystem extensions | Prefix recall and command/path completion implemented. Batch files, pipes and process/stream design remain deferred until selected. | COPY/MOVE cancellation and shared write/append/range services are delivered. [Write contract](sdk/FILE_WRITE.md). |
| 6 | BASIC compatibility and board extensions | Test GW-BASIC 3.23 source behavior alongside VERA, LCD, RTC, audio and input. | Selected. [Compatibility plan and first checks](basic/BASIC_NEXT_WORK.md). |
| 7 | MODPLAY performance and sound quality | Measure sustainable PCM rate, sample fidelity, CPU and memory on both systems. Skip playlists. | Expand the review if profiling identifies a shared bottleneck. [Measurement plan](audio/MODPLAY.md#playback-performance-follow-up). |
| 8 | PC-to-SD serial upload | Complete for the initial 0..65535-byte milestone: software and both-board functional checks pass, including CRC/retry/cancel and safe create/replace. The Z80 stability follow-up is resolved for now by owner acceptance. | [Usage](tools/SD_UPLOAD.md), [physical results](tools/SD_UPLOAD_PHYSICAL_20261224.md). Larger files and reconnect/resume are optional future slices. |
| 9 | Space/performance capacity | Current recovery/duplication pass is complete and passes software and scoped both-board SD checks. ROM programming and display review passed on both boards. Further placement changes belong to a selected feature. | 6502 SYSTEM image headroom is now 305 bytes, EDIT frontend 16 and ELIB 706, within unchanged regions. Both CPUs also reclaim utility and ROM workspace. [Measurements and hardware handoff](performance/CAPACITY_RECOVERY_20261224.md). |
| 10 | New CPU boards and backplane | 6809 first in the existing plan, then 8088; 8086/68000 follow chosen toolchain/ABI/addressing gates. Deliver wiring/PLD, startup/linker, ROM/system/syscalls, drivers and representative apps. | Large staged hardware/software projects; include emulator parity or an explicit linked follow-up. [Port direction](ROADMAP.md#additional-processor-ports). |
| 11 | Interrupt-driven I/O | Revisit when the new boards are available. Verify interrupt-line routing first. Agree wiring and vectors, dispatch/acknowledgment, bounded handlers and buffering; start with a forced diagnostic source, then UART/input. | Hardware plus resident-space/reentrancy design. Current boards remain polled. Not a commitment to preemptive multitasking. [Plan](hardware/INTERRUPT_ARCHITECTURE.md). |
| 12 | ATtiny in-system programming | Low priority. Resolve reset control and pin routing, exclusive GPIO ownership, image validation, diagnostics and external recovery before erase/program support. | Hardware prerequisites before implementation. Existing CPLD JTAG remains the update route; on-board GAL programming is excluded. [Requirements](hardware/IN_SYSTEM_PROGRAMMING.md). |
| 13 | 6502 RTC and audio amplifier | Complete. The owner moved the RTC and audio breadboard to the 6502 and confirmed both worked. | The new PCBs are being made with both components planned on board. |
| 14 | Larger optional architecture | Explicit CP/M/DOS binary compatibility, richer settings/VRAM/tile/asset formats, or separately evaluated host-front-end technologies. | Future projects, not requirements for the accepted OS/emulator. [Roadmap](ROADMAP.md). |

Each broad row needs a bounded first milestone before implementation. For
example, BASIC file writes are a separate slice from real arithmetic; an entire
new CPU port is not one undivided change. Larger designs do not become authorized
simply by appearing in this review menu.

## Game checkpoints and manual acceptance

RAYCAST campaign acceptance closed on 2026-12-28 after the owner reported a
successful controller-only playthrough. New levels, enemies, saves or rendering
changes would be separate projects.

BRICKRUN release review is complete. The pacing limits apply to sampled workloads.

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
