# ATtiny Input Adapter Plan

Date: 2026-08-01
Project: JRE8BOS
Status: first ATtiny261A prototype validated on Z80 hardware

## Goal

Build one input adapter board that works with all current JRE8BOS CPU boards.
The adapter owns timing-sensitive input protocols and exposes a simple,
CPU-paced host interface.

First prototype:

- ATtiny261A
- one PS/2 keyboard
- two SNES controller ports
- latch/clock/data host interface

Hardware validation so far:

- Z80 host protocol works through the 8255 mapping below.
- SNES controller 1 and controller 2 both produce stable state-change messages
  through the adapter.
- PS/2 keyboard reports `$AA` power-on/self-test as a status message, raw key
  down/up events, and first-pass translated character/control messages such as
  `<CR>`, shifted letters, lowercase letters, and space.
- `INPUT.COM` is the current diagnostic for this adapter path.

Future growth:

- ATtiny861A if firmware or queue RAM outgrows the ATtiny261A
- PS/2 mouse
- up to four SNES controller ports

## Host Interface

Required:

- `ADAPT_LATCH`: host output
- `ADAPT_CLOCK`: host output
- `ADAPT_DATA`: adapter output
- `+5V`
- `GND`

Strongly preferred:

- `ADAPT_READY`: adapter output, high when one or more messages are queued

Optional:

- `ADAPT_RESET`: host output
- `ADAPT_CMD`: host output for a later command/write channel

The host controls latch and clock. The adapter drives one data bit after latch
and after each clock edge. This keeps the host-side implementation practical in
C on 6502 and Z80.

## Message Format

Messages are 32 bits, shifted least-significant bit first within each byte:

```text
byte 0: type/flags
byte 1: device id
byte 2: value low
byte 3: value high
```

Initial message types:

- `0x00`: no data
- `0x10`: keyboard key down, value = raw PS/2 scancode
- `0x11`: keyboard key up, value = raw PS/2 scancode
- `0x12`: keyboard character, value low = ASCII/control character
- `0x20`: SNES controller state changed, value = active-pressed button mask
- `0x7F`: adapter status/debug

Initial device ids:

- `0`: keyboard
- `1`: SNES controller 1
- `2`: SNES controller 2

## ATtiny261A Pin Budget

The ATtiny261A has enough pins for the first prototype if the host command/write
channel is deferred.

Required signal groups:

- Host: latch, clock, data, ready
- PS/2 keyboard: clock, data
- SNES: latch, clock, data1, data2
- Power and reset/programming pins

Prototype symbolic pin map in the first firmware:

- PB0: host latch input
- PB1: host clock input
- PB2: host data output
- PB3: host ready output
- PB4: PS/2 clock input
- PB5: PS/2 data input
- PA0: SNES latch output
- PA1: SNES clock output
- PA2: SNES controller 1 data input
- PA3: SNES controller 2 data input

Keep the PCB/package choice compatible with the larger ATtiny861A family member
where practical, because the 861A has much more flash and SRAM.

## ATtiny261A PDIP-20 Prototype Pinout

This is the current prototype mapping for a 20-pin PDIP ATtiny261A/461A/861A
package. View is from the top of the chip, notch up.

```text
                 ATtiny261A PDIP-20

             +-----------------------+
 HOST_LATCH  | 1  PB0         PA0 20 | SNES_LATCH
 HOST_CLOCK  | 2  PB1         PA1 19 | SNES_CLOCK
 HOST_DATA   | 3  PB2         PA2 18 | SNES1_DATA
 HOST_READY  | 4  PB3         PA3 17 | SNES2_DATA
 +5V         | 5  VCC        AGND 16 | GND
 GND         | 6  GND        AVCC 15 | +5V
 PS2_CLK     | 7  PB4         PA4 14 | spare
 PS2_DATA    | 8  PB5         PA5 13 | spare
 spare       | 9  PB6         PA6 12 | spare
 RESET/ISP   | 10 PB7         PA7 11 | spare
             +-----------------------+
```

Power:

- Connect both `VCC` pin 5 and `AVCC` pin 15 to +5V.
- Connect both `GND` pin 6 and `AGND` pin 16 to ground.
- Put a 0.1 uF decoupling capacitor close to the chip between +5V and ground.
- Keep `RESET`/PB7 pulled up, or let the programmer provide the normal reset
  pull-up/reset wiring.
- The firmware clears `CLKPR` at startup so a factory CKDIV8 part runs at the
  full internal oscillator rate. This keeps PS/2 interrupt service fast without
  requiring fuse changes for the first prototype.

Programming note:

- AVR ISP uses PB0/MOSI, PB1/MISO, PB2/SCK, PB7/RESET, VCC, and GND on this
  device family.
- The prototype host interface also uses PB0, PB1, and PB2. For in-system
  programming, disconnect the host, use jumpers, or add enough isolation/series
  resistance that the host board and programmer do not fight each other.
- For first bring-up, removing the ATtiny261A and programming it in a TL866/XGecu
  programmer is simpler. Build `output/attiny/input_adapter_attiny261.hex`, load
  that hex file in the programmer software, and leave fuses at their factory
  defaults for the first smoke test.

## Prototype Connections

Host-side adapter header:

```text
JRE8BOS host          ATtiny261A
-----------           ----------
ADAPT_LATCH   ----->  pin 1  PB0
ADAPT_CLOCK   ----->  pin 2  PB1
ADAPT_DATA    <-----  pin 3  PB2
ADAPT_READY   <-----  pin 4  PB3
+5V           ----->  pins 5 and 15
GND           ----->  pins 6 and 16
```

Suggested first host mappings:

- Z80 8255:
  - PB4 -> `ADAPT_LATCH`
  - PB5 -> `ADAPT_CLOCK`
  - PC0 <- `ADAPT_DATA`
  - PC1 <- `ADAPT_READY`
- 6502 VIA2 Port B:
  - PB1 -> `ADAPT_LATCH`
  - PB2 -> `ADAPT_CLOCK`
  - PB3 <- `ADAPT_DATA`
  - PB4 <- `ADAPT_READY`

These suggested host mappings intentionally extend the retired direct SNES
controller wiring, but the ATtiny host protocol is now the active controller and
keyboard path.

PS/2 keyboard connector:

```text
PS/2 keyboard         ATtiny261A
------------          ----------
CLK            ---->  pin 7  PB4
DATA           ---->  pin 8  PB5
+5V            ---->  +5V
GND            ---->  GND
```

Use pull-ups on PS/2 clock and data. 4.7k to 10k is a reasonable starting range
for the prototype.

SNES controller ports:

```text
SNES port 1           ATtiny261A
-----------           ----------
pin 3 Latch    <----  pin 20 PA0
pin 2 Clock    <----  pin 19 PA1
pin 4 Data     ---->  pin 18 PA2
pin 1 +5V      ---->  +5V
pin 7 GND      ---->  GND

SNES port 2           ATtiny261A
-----------           ----------
pin 3 Latch    <----  pin 20 PA0
pin 2 Clock    <----  pin 19 PA1
pin 4 Data     ---->  pin 17 PA3
pin 1 +5V      ---->  +5V
pin 7 GND      ---->  GND
```

The firmware enables internal pull-ups on SNES data inputs. External pull-ups
can be added if the cable run or controller behavior looks noisy.

## Firmware Shape

Firmware lives under `src/attiny/input_adapter/`.

Windows AVR setup notes are in `docs/AVR_TOOLCHAIN_WINDOWS.md`.

Build output is planned under `output/attiny/`:

- `input_adapter_attiny261.elf`
- `input_adapter_attiny261.hex`

Use `make attiny_input_adapter` after installing an AVR toolchain that provides
`avr-gcc` and `avr-objcopy`. Use `make attiny_input_adapter_program` only after
setting `ATTINY_AVRDUDE_PROGRAMMER` for the programmer in use; the default is
`usbasp`.

If programming with a TL866/XGecu programmer, only use `make
attiny_input_adapter`; then load the generated `.hex` manually in the programmer
software.

Main responsibilities:

- Use interrupt-on-change sampling for PS/2 keyboard clock.
- Decode PS/2 set-2 make/break prefixes.
- Queue keyboard events.
- Periodically poll the two SNES controller ports.
- Queue controller state-change messages.
- Serve queued messages through the host latch/clock/data protocol.

First firmware should prioritize:

- correctness over compactness
- small fixed queue
- keyboard scancode events before full ASCII translation
- two SNES ports

Current first pass:

- `adapter_protocol.h` defines the 32-bit message constants shared by the
  firmware plan.
- `input_adapter_attiny261.c` samples PS/2 clock falling edges from PB4/PCINT12,
  accepts both set-2 `F0 xx` breaks and set-1 high-bit breaks, reports PS/2
  status bytes such as `$AA` as adapter status messages, emits first-pass
  ASCII/control character messages for common set-2 keys, resets incomplete
  PS/2 frames after a timeout, polls two SNES controller ports, queues
  controller state changes, and shifts queued messages to the host.
- To keep the small ATtiny261A queue usable for console typing, translated
  console keys enqueue only `ADAPT_MSG_KEY_CHAR`. Raw key down remains for
  non-translated keys; key-up messages are currently suppressed except for
  internal shift-state tracking.
- This firmware is intentionally not part of the normal 6502 or Z80 builds. It
  has separate `make attiny_input_adapter` and
  `make attiny_input_adapter_program` targets.
- The ATtiny261A build is guarded at 2048 flash bytes. The first translation
  pass is close to that limit; additional keyboard features may require trimming
  or moving to ATtiny861A.

Validated examples from Z80 hardware:

```text
INPUT status dev $00 val $00AA
INPUT key down dev $00 val $005A
INPUT char dev $00 val $000D <CR>
INPUT key up dev $00 val $005A
INPUT char dev $00 val $004C 'L'
INPUT char dev $00 val $006C 'l'
INPUT char dev $00 val $0020 ' '
```

## JRE8BOS Host Shape

The host side should use a small shared adapter driver with platform callbacks:

- set latch
- set clock
- read data
- read ready
- delay

The generic 32-bit host message reader exists in
`src/drivers/driver_input_adapter.c` and is linked into both `INPUT.COM` and
`SYSTEM.BIN`.
The first resident integration feeds translated keyboard character messages into
`console_getline()` while leaving the serial UART as a fallback input path.
The system drains adapter messages into a small resident character queue so raw
key down/up messages do not block later character messages. Controller messages
are ignored by the shell for now; expose them through OS vectors only after a
game or resident input API needs them.

## First Host Tests

Build fresh SD-card files after changing the adapter code:

```text
make z80
make 6502
```

The current test commands are:

- `INPUT.COM`: ATtiny host protocol test. This clocks 32-bit messages from the
  adapter through `ADAPT_LATCH`, `ADAPT_CLOCK`, `ADAPT_DATA`, and
  `ADAPT_READY`.
  - `input watch [count]`: print all queued messages.
  - `input chars [count]`: print only translated character/control messages.
  - `input snes [count]`: print only SNES controller state changes, including
    button names.
  - `input lines`: show host `ready` and `data` line state.

Recommended ATtiny smoke-test order:

1. Program the ATtiny with `output/attiny/input_adapter_attiny261.hex`.
2. Power the adapter and host from the same ground reference.
3. Boot JRE8BOS with the freshly built `INPUT.COM`.
4. Run `input lines`.
   - Expected idle shape after reset: `ready 0`.
   - `data` may be either 0 or 1 when no message is active.
5. Press and release a PS/2 key, then run `input`.
   - Expected key press message: `INPUT key down dev $00 val $00xx`.
   - Expected key release message: `INPUT key up dev $00 val $00xx`.
   - Set-2 Enter should produce `$5A`; set-1 Enter should produce `$1C`.
   - The current adapter also emits first-pass `INPUT char` messages for common
     set-2 keys.
6. Press or release a SNES button, then run `input`.
   - Expected controller message: `INPUT snes dev $01 val $xxxx` or
     `INPUT snes dev $02 val $xxxx`.
7. Run `input watch 20` while pressing keys or controller buttons.
   - The command prints 20 queued adapter messages and then returns to the
     shell.
8. Run `input chars 20` while typing simple keys.
   - Expected examples include `'a'`, `<CR>`, `<BS>`, and shifted letters.

If `input watch 20` appears to wait forever, the adapter is not asserting
`ADAPT_READY` or no input events are being queued. Run `input lines` first to
confirm the ready line and wiring.
