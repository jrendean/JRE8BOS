# Next work

Updated 2026-12-07. This is the **single project-level ordered backlog**.
[WORK_STATUS](WORK_STATUS.md) records accepted behavior and pending checks;
[ROADMAP](ROADMAP.md) explains longer-term direction. Domain plans specify
features, not a second competing project queue. Historical progress logs are
[archived](completed/planning/README.md); old pending items do not reopen acceptance.

## Next recommended work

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
