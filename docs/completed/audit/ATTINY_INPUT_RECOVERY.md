# Combined ATtiny input recovery update

2026-12-05. Implemented, automatically validated and hardware-accepted on both
6502 and Z80 systems by user report after the three scoped checks below.
One main HEX includes these fixes and the previously accepted SNES recovery.
ROM, SYSTEM, SD files, wire ABI, pin assignments, clock delays and fuses are unchanged.

## Changes and ownership

- **Keyboard held state:** a 64-byte normal/E0 bitmap tracks reported non-modifier make/break
  input even if the output FIFO rejects an event. After INPUT_LOST, foreground
  preparation replays held raw KEY_DOWN states once the FIFO drains. It never
  replays CHAR/NAV events or invokes F11/F12 handlers, so recovery cannot retype
  lost text or rerun those commands.
- **Mouse buttons:** the parser keeps the latest complete packet's button state
  separately from its last published state. Post-loss snapshots use that current
  state, including a press followed by release while the FIFO was full. All five
  represented button bits are retained when an ID-4 stream is available. Recovery
  does not synthesize movement or wheel ticks.
- **Modifiers:** left/right Shift and Ctrl are independent; releasing either
  side leaves the other active. Shift is normalized before XOR with Caps Lock.
  Repeated Caps make codes do not retoggle its logical lock state.
- **Set-2 framing:** F7's high-bit make code stays `$83`; F0 remains the break
  prefix. PrintScreen's fake extended Shift does not alter real Shift state.
  The complete Pause sequence is consumed without phantom Ctrl/NumLock events;
  Pause has no new application binding. A malformed sequence reports loss and
  resumes parsing at the mismatching byte. Keyboard overrun/error bytes do not
  become phantom key presses.
- **Resets/errors:** keyboard successful BAT (`$AA`) or damaged RX clears untrustworthy held/modifier
  state. Mouse BAT stops decoding and requests the existing bounded renegotiation,
  avoiding an assumed wheel packet length after a device reset. Mouse RX damage
  similarly discards uncertain partial input. A fresh valid packet establishes
  mouse state again. These are not guarantees of universal hotplug compatibility;
  the existing F11 retry remains available.
- **Host aborts:** a short or timed-out transfer of a real message schedules
  INPUT_LOST and state replay. Completed 32-clock frames and empty reads do not
  report spurious loss.

The FIFO remains 15 usable entries; snapshots are generated after it drains,
not pushed back into that full FIFO. Mouse/keyboard replay and bitmap ownership
remain in foreground code. The ISR only adds a loss flag on an incomplete
transaction; it does not walk bitmaps, coalesce packets or allocate memory.
SNES retains its existing post-marker per-port replay.

FIFO congestion preserves observed physical states; corrupted/missing device
bytes cannot be reconstructed. On keyboard RX damage the bitmap is invalidated
rather than replaying potentially stuck keys. Typematic/new make reports or a
release/repress restore that state. Loss markers remain visible to consumers;
this does not promise exact recovery of historical press/release edges.

## Review scope and evidence

Reviewed all maintained adapter C/header modules: host serializer/timeout,
foreground FIFO/replay, PS/2 RX parity/stop/timeout, command TX/handoff, keyboard
translation/prefix/modifier handling, mouse negotiation/packet decoding and SNES
polling. Existing bounded, interrupt-masked command transmission and its timing
constants are retained; no speculative transport retiming is included. US layout
and the existing feature surface remain the baseline.

Tests reuse `adapter_host.inc` for host wire transactions. `recovery_test.c`
uses an independent receiver implementing the existing INPUT_LOST reset contract.
Six scenario groups fail on the old `f07f9c0` firmware and pass on both new profiles:
mouse replay, keyboard replay/no synthetic text, modifiers, Set-2 framing,
aborted/completed/empty host transactions and device/RX reset recovery. Existing
SNES, motion endpoint/saturation, wheel, interleaved RX/host, timeout, command
parity and ACK-handoff tests also pass. Fixtures explicitly consume the newly
required recovery reports instead of treating them as motion samples.

These are production C protocol tests under sim65 with fake registers, not an
AVR instruction-timing emulator. Both AVR profiles also build without warnings
and pass the flash-size gate. GCC stack-usage output records a 21-byte ISR frame
and 15-byte main frame; these are individual frames, not a measured total peak.
The installed device header specifies 512 SRAM bytes. Static usage leaves 286
bytes for the stack; no heap or recursion is introduced.

| Image | Flash bytes (text + data) | Initialized RAM | BSS | Static RAM |
| --- | ---: | ---: | ---: | ---: |
| Fresh accepted SNES baseline, wheel | 4812 | 2 | 154 | 156 |
| Combined main wheel build | 5394 | 4 | 222 | 226 |
| Combined standard build (test output only) | 5370 | 4 | 222 | 226 |

Default-build cost: **582 flash bytes and 70 static RAM bytes**. Standard and
stack-instrumented builds stay in `output/experiments/attiny-recovery`; the
instrumented wheel binary matches the main binary byte for byte.

```powershell
powershell -File scripts/test_input.ps1
make attiny_input_adapter
make attiny_input_adapter ATTINY_MOUSE_WHEEL=0 OUTDIR=output/experiments/attiny-recovery/standard
```

To focus a fixture while debugging: `scripts/test_input.ps1 -Fixture recovery`.
Run a scenario individually with the resolved sim65 tool and
`output/tests/input/recovery_0_test mouse` (or keyboard/modifiers/protocol/host/reset).

## Final image and hardware checks

Flash only `output/attiny/input_adapter_attiny861a.hex` to each adapter being
updated, then cold-power-cycle the board and PS/2 devices. This is the combined
image; do not flash the standard or instrumentation copies as an extra step.

HEX SHA256: `55A101CF1295A8EF4A109C933729DE7522B0EFEA2D9220065D7FB211FEC29B11`.
Binary SHA256: `EB3CBDA689BC9E0865B5052D320F864CD0E8F5BFEF856286B358D97501AC9AF2`.

Three short checks per updated adapter:

1. `INPUT CHARS 20`: type normally; hold both Shift keys, release one, and type
   a letter (still uppercase). Release the other and type again (lowercase).
   Check Caps Lock/Shift interaction, then turn Caps off. Ctrl-C exits; optionally
   hold both Ctrl keys, release one and use the other with C to exit.
2. `INPUT MOUSE 20`: first press/release left, right and middle without moving,
   then scroll both ways and move. Expect the button states to return to zero,
   correct scrolling and movement. Ctrl-C exits early if needed.
3. `INPUT SNES 8`: hold/release Up and a face button on port 1. Expect nonzero
   states followed by zero releases; Ctrl-C exits early if needed.

The deliberate overflow, reset and short-transfer cases are automated. No manual
queue flooding, device hotplug, ROM flashing or broad BASIC/game retest is required.
Both systems passed these checks on 2026-12-05. They remain reproduction steps,
not outstanding hardware work; deliberate fault recovery is covered automatically.

## Protocol references

The implementation is independently written. These are protocol references,
not imported driver code:

- [Digilent PmodPS2 reference manual](https://digilent.com/reference/_media/pmod%3Apmod%3ApmodPS2_rm.pdf), keyboard make/break and scan-code table.
- [Semtech UR6HCPS2-SP40 datasheet, mirrored](https://datasheet4u.com/pdf/299316/UR6HCPS2-SP40.pdf), Set-2/Pause/PrintScreen table.
- [Linux atkbd status and Set-2 handling](https://github.com/torvalds/linux/blob/master/drivers/input/keyboard/atkbd.c), cross-check for F0/E0/E1, BAT and error semantics; no Linux implementation is copied.
