# Input, Cancellation And VERA Regression Checks

Run `make test_control` from the repository root with the normal cc65 and z88dk
toolchains installed. Generated binaries and RAM dumps live in
`output/tests/control/`; nothing in this directory is linked into shipped images.

`test_control_followup.ps1` also builds the actual TYPE/HEXDUMP/VERA entry points
with both compilers. Tests cover pre-read and mid-output cancellation, close-on-
error, bank-object ownership, empty files, and bitmap/tile/sprite abort recovery
before error output. Its artifacts live in `output/tests/control-followup/`.

`make test_input` checks wheel negotiation/packets and production adapter key/
queue handling with placeholder AVR registers (not electrical timing).
It also exercises both profiles and a device-side pin sequence against the
production transmitter on both ports, including rising-edge bit sampling,
parity, stop, ACK/NACK and immediate FA response handoff. The saved old TX
implementation is rejected by the rising-edge bit assertion.
`make test_media` checks the shared app services under sim65 and Z80 execution;
see [APP_MEDIA.md](../../docs/sdk/APP_MEDIA.md). These targets are included in
`make test`. Physical wheel/board timing and Ctrl-C latency remain separate.

- `control_test.c`: actual input routing and cancellation helpers, resource
  ownership/cleanup and palette restoration, including stalled read increments.
- `game_test.c`: the actual game entry point against fake files/input/VERA.
  Covers cleanup, paths, truncated files, corruption, movement, input flooding,
  address/counter faults, stalled reads, and read-only versus writable video bits.
  Runs under both cc65/sim65 and the production Z80 compiler/z88dk-ticks.
  Six further cases cover shared mouse motion/wheel, held-key release with raw/
  character pairing, input loss, wrong-device characters and coordinate bounds.
- `mmio_vera_test.c`: real generated 6502 backends, register addresses and values.
  The runner also checks generated stores to prevent an indexed-MMIO regression.
- `bench_marker_test.c`: preservation of unrelated UART bits and the initial LED
  state for both platform implementations.
- `file_control_test.c`: real COPY/MOVE entry points and control helper against
  fake OS/FAT operations, under both CPU compilers. Thirteen cases per command
  cover pre-start cancellation, normal single/batch operation, queued requests
  during a file or overwrite, directory scanning, unrelated input and failures.
  Polling inside an overwrite or MOVE copy/delete unit fails the test. Fakes
  invalidate directory cursors on every open to catch batch iterator regressions.
  Existing destinations, completed outputs, untouched sources, directory closure,
  one abort message and nonzero cancellation status are checked.

These are retained regression tests, not temporary hardware probes or a whole-board
emulator. Z80 port functions are C fakes; simulated RAM cannot validate physical
VERA bus cycles, chip-select timing or CPU electrical behavior. Keep hardware smoke
tests and normal memory-map validation alongside these checks.

The field-bit case failed under the old optimized Z80 conditional-mask code and
passes with the comparison mask table. The stalled-read case requires full game
verification to succeed with explicit byte addresses; corruption must still fail.

`make test_psg` separately runs `psg_test.c` under both CPU compilers. Seventeen
cases per CPU cover the real audio command's pulse/noise bytes, output routing,
continuous raw commands, validation, version/mirror reads and stop-all on normal
completion, pre-start/in-test Ctrl-C, mirror faults and missing VSYNC. Fakes
reject writes outside PSG space, IRQ-enable changes and unrelated status clears.
These checks do not establish that the physical PSG/DAC/amplifier produces audio.

## Audit boundary fixtures

`test_control.ps1` also runs the shared portable fixture runner for path/string
bounds, dump termination, I2C clock stretching, BANK preservation/EOF/cleanup,
DATE decimal overflow, short Intel HEX headers, I2C diagnostic read failures and
exact-file path splitting. The path fixture deliberately models the OS
normalizer's root-stripping contract; native guest `audit-frontends` checks its
real DIR/ATTRIB consumers. COPY/MOVE retain thirteen transaction scenarios each.
Run only the affected fixture while iterating; the full control suite is a
combined acceptance gate, not a requirement after documentation-only edits.

## Retained responsiveness cases

GAME cases also cover a raw directional down/up pair followed by an unrelated
character, mouse input and Ctrl-C arriving during frame waits, a missing-VSYNC
timeout, and slow mouse reads spanning VSYNC. Slow reads must produce an
intermediate sprite update before the queued batch is consumed. Both production
compilers exercise these cases; hardware responsiveness remains a separate check.
