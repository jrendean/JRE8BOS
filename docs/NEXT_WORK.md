# Next work

Updated 2026-12-08. This is the **single project-level ordered backlog**.
[WORK_STATUS](WORK_STATUS.md) records accepted behavior and pending checks;
[ROADMAP](ROADMAP.md) explains longer-term direction. Domain plans specify
features, not a second competing project queue. Historical progress logs are
[archived](completed/planning/README.md); old pending items do not reopen acceptance.

## Next recommended work

User-requested first-person game work (2026-12-07): the bounded
[BOS BREACH / RAYCAST](games/RAYCAST.md) prototype is implemented and validated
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
Next is one physical turn/center-response and 40R quality/speed comparison of
the matching three-file package. Enemy behavior and levels were not selected.
After that comparison, select the next bounded performance change from the
[remaining optimization inventory](games/RAYCAST_OPTIMIZATION.md). Recover
memory headroom before adding tables/unrolling; cold-angle work, actual 72-row
composition, VERA traffic and input-to-picture latency remain candidates, not
already-authorized implementation tasks. Save the revision-7 measurements as
the comparison baseline.
[Results and handoff](games/RAYCAST_RESPONSIVE.md). This is an original raycaster,
not a Doom engine port.

BRICKRUN release readiness: phase profiling and the first measured rendering/
compiler pass are complete on both emulated CPUs, with unchanged state/pixels
and bounded no-catch-up behavior. [Results and limits](completed/games/BRICKRUN_PACING.md).
Choose the next timing goal explicitly: heavy combined probes still take 42/58 ms
of work at 10 MHz. Strict wall-clock pacing needs further input/render scheduling
work; difficulty, serve angles, lives and all-layout play review remain separate.
[Remaining game boundary](games/BRICKRUN.md). No hardware repeat is pending for
the equivalent-output optimization batch.

The shared file picker and redraw follow-up are complete and accepted by user
report, 2026-12-06. No hardware repeat remains pending.
[Archived scope and evidence](completed/sdk/FILE_PICKER.md). Playlists and browsing
during playback remain separate work.

## Accepted preceding sequence

1. **BENCH counter limits and documentation reconciliation:** complete and automatically validated on both CPUs; committed as `f1e1ee9` before MODPLAY.
   [Contract and evidence](performance/BENCH.md). No new hardware test required.
2. **MODPLAY interactive controls:** complete; scoped hardware checks passed on
   both boards, 2026-12-06. [Archived evidence](completed/audio/MODPLAY_CONTROLS.md).
   Playlists, new effects, tracker editing and streaming are separate work.
3. **Generic game-defined settings:** complete; both-system hardware acceptance
   closes the schema/discovery, stable-ID save and distinct-consumer batch,
   2026-12-06. [Archived evidence](completed/games/GAME_SETTINGS_SCHEMA.md).

The three items above, VI extensions and initial modeless EDIT workflows are
accepted by user report. [Editor evidence](completed/apps/EDITOR_FUNCTIONAL_WORKFLOWS.md).
DOS-style ASCII/ANSI EDIT, basic mouse menu/cursor support and shared VI
relocation/file transitions are accepted by user report, 2026-12-06.
[Archived editor evidence](completed/apps/EDITOR_GUI.md). This authorized batch
is complete; no editor hardware repeat is pending. Mouse wheel/dragging and
mouse-operated dialog buttons remain optional extensions. Select further work
from the bounded candidates below rather than reopening accepted workflows.

Shared serial Escape lookahead is complete and accepted on both boards,
2026-12-06. [Archived scope and evidence](completed/sdk/SERIAL_ESCAPE.md).

## Other bounded candidates

- Resolve the remaining source/license facts in [THIRD_PARTY](../THIRD_PARTY.md).
  The repository-wide audit is complete; missing facts are explicitly unresolved.
- Common command-option helpers only when two consumers establish the same
  contract and linked size/timing demonstrate a benefit.
- Close specific VERA firmware/SPI investigations with explicit evidence;
  historical speculation is not proof of a remaining defect. [Open record](hardware/VERA_SPI_REVIEW.md).

## Larger deferred work

| Area | Remaining boundary |
| --- | --- |
| BASIC | Selected integer milestone and latest performance batch are accepted. Optional real math, multidimensional arrays, write/append, CONT, structured source, LCD/RTC bindings and richer formatting remain in the [domain backlog](basic/BASIC_NEXT_WORK.md). No new language expansion is authorized by routine optimization. |
| Native games | BRICKRUN and saved shared controls are accepted. Difficulty/release polish and a strict worst-case pacing contract remain separate work. GAME.COM is the diagnostic foundation, not the playable BRICKRUN. |
| Music | Additional MOD effects, playlists, tracker, oversized-file streaming and background game music need separate contracts/budgets. Standalone playback is already accepted. |
| Filesystem/shell | Safe mid-file cancellation, random/in-place writes, BASIC write channels and larger shell features remain separate. Batch files/pipes remain deferred. |
| Hardware/ports | Staged 6809, 8088/8086 and 68000 bring-up, backplane work and interrupts need their own software/wiring gates. Current systems remain polled. |
| ATtiny programming | Requirements documented; reset/routing hardware and a recovery plan are prerequisites. CPLD uses its existing JTAG header; on-board GAL programming is excluded. |
| Emulator | Feature development remains paused. Existing core supports tests; accuracy gaps are in its [accuracy record](../emulator/docs/ACCURACY.md). No rewrite or framework migration is authorized. |

## Standing work alongside delivery

Measure performance, code/RAM/stack/bank use and redundant copies with identified
before/after binaries. Reuse shared OS/SDK/build/test code where contracts agree;
retain independent oracles, CPU bus differences and documented tradeoffs.
Validate the smallest relevant scope, keep logs under output, and batch physical
checks. These are ongoing practices, not another unfinished all-code audit.
Revisit SIEVE on new CPUs, crystals or emulator timing changes; preserve prior
results. [Development rules](DEVELOPMENT.md), [SIEVE](performance/SIEVE.md).
