# Serial Escape and arrow decoding

The shared resident decoder in `src/sys/sys_input.c` serves console line input
and the public `input_poll` ABI on both CPUs. Applications need no private ANSI
parser or Escape workaround. PS/2 keyboard and other adapter events are unchanged.

## Contract

An idle poll returns immediately. Ordinary characters do not wait or read VERA.
After receiving serial Escape (`$1B`), the decoder permits one short lookahead:

- `ESC [ A/B/C/D` produces the existing up/down/right/left navigation event,
  including when continuation bytes arrive separately within the grace period.
- Escape alone expires into one literal character `$1B` without another key.
  `ESC [` without a final byte also expires into one Escape; `[` is discarded.
- An unsupported sequence retains the previous policy: emit Escape, queue its
  unexpected final character, and discard an intervening `[`.
- Bytes already available take precedence over expiry. After expiry, later
  bytes start a new ordinary input transaction. The grace period covers the
  entire prefix; receiving `[` does not restart it.
- Adapter-first and console-first attempts still alternate between events.
  A null output pointer consumes nothing. Ctrl-C remains an ordinary `$03`
  event, including when queued behind an unsupported sequence.

This is a **bounded prefix wait**, not a strictly zero-wait event API: one poll
can spend approximately 8.2–8.7 ms resolving a received serial Escape at current
VGA timing. It never waits for the first input byte. Real-time callers should
allow that occasional latency; this change does not establish a hard scheduling
guarantee for background audio or games. Ctrl-C has no prefix delay.

## Clock and ownership

VERA register 8 reads the low eight bits of the current scanline. The decoder
continuously samples that register until it observes 256 lines of progress,
using unsigned low-byte differences across wrap. Current VGA lines take 32 us;
the clamped vertical blank interval can extend the wait by about 0.4 ms.
This uses video time rather than a CPU-dependent loop count. A changed video
timing requires a new timeout budget. Register meanings are documented in the
[VERA rev4 reference](https://github.com/fvdhoef/vera-module/blob/rev4/doc/VERA%20Programmer%27s%20Reference.md).
The implementation is project C code, not copied reference RTL.

Continuous sampling during one transaction avoids aliasing a periodic scanline
counter when an application normally polls only once per frame. There is no
new OS monotonic clock or IRQ dependency. Only register 8 is read: the decoder
does not acknowledge pending VSYNC, change CTRL/IEN/IRQ compare, access VRAM,
or consume an application's frame deadline. It adds no persistent RAM state.

A missing/stopped raster is contained by 1024 consecutive unchanged reads.
That is a finite fault fallback, not a calibrated timeout; its duration depends
on CPU speed. Normal current-board blanking is much shorter than that bound.

## Validation and deployment

### Serial terminal pacing

Use **0 msec/character transmit delay** for interactive editors and the picker.
ANSI arrows are multi-byte keys. Spacing their bytes beyond the Escape grace
period emits Escape followed by ordinary `[A`/`[B`/`[C`/`[D` text, which can
cancel a dialog before the trailing bytes arrive. Tera Term applies its
[transmit delay](https://teratermproject.github.io/manual/5/en/menu/setup-additional-serialport.html)
between sent characters. The user confirmed that zero character delay fixes
picker arrows, 2026-12-06; physical CPU coverage was not specified in that report.
Keep a separate paced-paste setting/profile when needed for long shell commands.
Per-line delay can remain; it does not split an arrow sequence. The OS deadline
and audio polling budget are unchanged.


Focused compiler fixture (6502 simulator and Z80 instruction runner):

```powershell
scripts/test/test_portable_fixture.ps1 -Name serial-escape -Sources @('tests/control/serial_escape_test.c','src/sys/sys_input.c') -SymbolPrefix escape_test -Z80Define ESCAPE_Z80_TEST
```

Native guest check using the existing emulator core and current system binaries:

```powershell
scripts/test/test_editor_guest.ps1 -OnlyCase escape -ClockHz 5000000,10000000,20000000
```

The guest checks VI insert-mode exit, EDIT dialog cancellation, delayed serial
arrows and preservation of pending VSYNC/IRQ/display-control state. Its reported
first-response time includes editor dispatch/render preparation; it is not a
decoder-only timing measurement. The independent arrival/raster fixture covers
wrap/blanking, late/truncated/unsupported sequences, reset, Ctrl-C retention,
source fairness, immediate ordinary input and a stopped counter. The existing
control fixture's `routing` case also passes; unrelated suites need no repeat.

The implementation and these scoped hardware checks are accepted on both boards
by user report, 2026-12-06. [Archived evidence, costs, acceptance scope and hashes](../completed/sdk/SERIAL_ESCAPE.md).
Accepted checks need no repeat for unrelated changes.
