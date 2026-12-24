# EDIT dialog redraw follow-up, 2026-12-24

The user accepted the physical mouse controls on both boards, but reported slow
Open-dialog drawing and whole-dialog repainting while navigating file lists.
The [measured results](EDIT_DIALOG_PERF_20261224.csv) compare fresh builds of baseline
`7ce1a7b` with this renderer change, using the same cc65/z88dk options, installed
VERA profile, 10 MHz emulated CPU clocks and 38400-baud UART. Both measurements
use the original SYSTEM.BIN; the system-wide wheel preference is separate work.
These are guest-cycle measurements, not physical wall-clock timings.

## Change and result

Panel drawing now clips comparison/output to its rectangle, preserves untouched
shadow cells and skips unchanged text when its color/style remains valid. Frame
creation, list rows, directory path and Help hint have separate invalidation
flags. A page/filter change composes each list row once, including empty tails,
without repainting the frame or buttons. Selection changes repaint the old and
new highlights. Filename typing updates its field without touching list chrome.

Opening emits 1,982 serial bytes instead of 10,740 (82% less). A page change emits
384 instead of 11,059 (96.5% less). Opening costs about 2.8 times fewer cycles;
page changes are about 6.3 times faster on Z80 and 8.5 times faster on 6502.
Document typing remains within its existing 8-million-cycle/4096-byte gate.

The bounded directory model is unchanged. Only EDIALOG borrows temporary flat
work at $4150 for its file-info/path scratch, above the renderer's $4100-$414F
feedback backup. A compile-time bound keeps the workspace below $4200. Its
persistent page stays below $2600. Other picker consumers retain their allocated
workspace. No extra banks, filesystem implementation or assembly were added.

## Verification

- Both CPUs pass document/menu/save/undo workflows, selection and dialog-button
  controls, directory/filter navigation and the focused redraw budget case.
- The portable surface fixture on both compilers observes terminal writes and
  bank-cache contents independently. It checks clipping, unchanged spans,
  highlight colors, feedback preservation, invalid geometry and recovery after
  a failed shadow read. Failed partial reads cannot publish unknown outer cells.
- The guest performance case checks empty tail rows and frame corners. An ANSI
  observer rejects text writes to unchanged chrome during selection/paging or
  outside the filename field during typing. Explicit cycle/byte budgets reject
  the old renderer; that negative control failed its opening budget as expected.
- Complete serial CSI frames are queued as wire packets; deliberately split
  Escape tests remain separate. Both CPU serial Escape/editor checks pass.

`make test_editor_surface` runs the focused portable fixture. `make test_edit`
includes it and the redraw guest case. For an individual CPU:

```
powershell -ExecutionPolicy Bypass -File scripts/test_editor_guest.ps1 -Editor EDIT -OnlyCase edit-dialog-perf -Machine 6502
```

`-AppRoot` selects previously built app artifacts for controlled comparisons;
`edit-dialog-baseline` records the same measurements without the new budgets.
Raw evidence and build-size logs are under `output/experiments/edit-dialog-perf/`.
On both physical boards the OS-directory dialog emits 2,096 bytes, selection
119 and paging 436; serial observers verify writes stay inside changed list
regions. The user accepts redraw speed on both boards, 2026-12-24.
[Follow-up observations](../../apps/APP_WORK_FOLLOWUP_PHYSICAL.md) also record
the separately discovered filename bug; it does not reopen this redraw scope.
The preceding package's [functional acceptance](APP_WORK_PHYSICAL_20261224.md)
remains recorded.
