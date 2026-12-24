# SNES state recovery after input loss

2026-12-05. Implemented, automatically validated and hardware-checked by user report. The SNES press/hold/release check passed; the adapter/board count was not specified.
This is a separate ATtiny firmware batch after accepted OS/ROM commit `e8cfdf1`.
The ROM, SYSTEM, app ABI, SD files, pin map and fuses are unchanged.

This accepted image is now the historical baseline for the
[combined keyboard/mouse/adapter update](ATTINY_INPUT_RECOVERY.md). Its hash
below records that earlier acceptance; use the combined report for the current
main HEX and its accepted hardware checks on both systems.

## Problem and change

The event FIFO has 15 usable entries. Previously `snes_poll` updated its cached
state before testing whether enqueue succeeded. A rejected press or release
therefore looked delivered and would not retry while the controller stayed still.

There is a second recovery boundary: the existing INPUT_LOST marker clears held
state in SDK consumers (`src/apps/common/app_input_state.c`). An unchanged held SNES
button must be sent again after that marker, even when its original event was
delivered before an unrelated keyboard/mouse overflow.

Firmware now updates a port's cache only after successful enqueue. Successfully
queuing INPUT_LOST also marks all four ports for a fresh snapshot. Each port
clears its resync bit only after enqueue succeeds; the next poll samples current
pins, rather than retaining a stale failed snapshot. FIFO ordering puts these
recovery snapshots after the loss marker. Another loss schedules another replay.

This restores current held/released state after congestion; it cannot reconstruct
brief press/release edges that both happened during loss. INPUT_LOST still reports
that limitation. Normal steady-state polling sends no duplicate snapshots.

## Evidence and size

`tests/control/adapter_test.c` executes production polling, FIFO preparation and
host serialization with fake GPIO registers. Its independent receiver clears
held state on INPUT_LOST, matching the documented client contract. Cases cover:

- Full-FIFO rejection of first presses, followed by retry on all four ports.
- Unchanged holds replayed after unrelated loss clears the receiver.
- Partial enqueue with one free slot and a marker behind an earlier release.
- Latest pin values during recovery, alternating port identities, releases and
  silence on later unchanged polls.

The fresh `e8cfdf1` firmware fails the first rejected-press cache assertion.
The fixed firmware passes both standard and wheel profiles along with existing
mouse negotiation, receive-integrity, host serialization/timeout and PS/2 TX tests:

```powershell
powershell -File scripts/test_input.ps1
make attiny_input_adapter
make attiny_input_adapter ATTINY_MOUSE_WHEEL=0 OUTDIR=output/tests/input/snes-standard
```

These tests validate production C protocol logic under sim65 with register stubs;
they do not emulate AVR instruction timing or physical SNES signaling. Both AVR
profiles also compile successfully and pass the existing flash-size gate.

| AVR profile | Flash bytes (text + initialized data) | BSS bytes |
| --- | ---: | ---: |
| Fresh baseline, wheel | 4770 | 153 |
| Fixed, wheel (main HEX) | 4812 | 154 |
| Fixed, standard (test output only) | 4788 | 154 |

The fix costs 42 flash bytes and 1 BSS byte in the default wheel build. It adds
no interrupt-handler work; FIFO/state decisions remain foreground-owned.

Main flash image: `output/attiny/input_adapter_attiny861a.hex`.
SHA256: `0428554F60493DC1FB5FD0C37A32C76B79F710350BAAE253000288C278F0918A`.
The standard-profile experiment stays under `output/tests/input/snes-standard`;
it does not replace the main wheel-capable HEX.

## One hardware check per updated adapter

Flash the main HEX using the existing procedure, then power-cycle normally.
No ROM flashing, SD copy, fuse change or full BASIC/game test battery is required.

Run `INPUT SNES 20` with a controller in port 1. Hold Up for a second and release,
then hold a face button and release. Expect the correct port, nonzero states on
presses and `$0000` on releases. An unchanged hold should not stream duplicates.
Press Ctrl-C to stop the watch before 20 events if needed.

The deterministic full-FIFO/loss-marker cases are automated; no manual attempt
to flood the queue is requested. Record which adapter/board passed before
marking this firmware batch hardware-accepted.
