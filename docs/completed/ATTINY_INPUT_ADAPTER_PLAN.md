# ATtiny Input Adapter Plan

Date: 2026-08-01
Project: JRE8BOS
Status: complete. ATtiny861A firmware and host integration, including mouse
wheel support, are hardware-accepted on both Z80 and 6502 (2026-11-28).

## Goal

Build one input adapter board that works with all current JRE8BOS CPU boards.
The adapter owns timing-sensitive input protocols and exposes a simple,
CPU-paced host interface.

Current prototype:

- ATtiny861A
- one PS/2 keyboard port
- one PS/2 mouse port
- four SNES controller ports
- latch/clock/data host interface

Hardware validation so far:

- Z80 host protocol works through the 8255 mapping below.
- SNES controller state-change messages are supported on all four adapter ports.
- PS/2 keyboard reports translated character/control messages such as `<CR>`,
  shifted letters, lowercase letters, and space.
- PS/2 mouse movement and button messages are implemented and visible through
  `UTILS\INPUT`.
- `UTILS\INPUT` is the current diagnostic for this adapter path.

Current growth:

- SNES controller 3 and controller 4 use the formerly spare PA4/PA5 pins.
- Separate PS/2 mouse enable, movement packets, and button packets are in
  firmware on PA6/PA7.
- Wheel negotiation/packets are implemented/tested and physically accepted on
  both Z80 and 6502 on 2026-11-28: ID 03, FA reply, no startup error,
  scrolling in both directions, movement and left/right/middle button release.
  User confirms both boards after flashing the main HEX; see firmware README
  and WORK_STATUS. Wheel support is now included in the default main build.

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
- `0x13`: keyboard navigation, value low = 1 left, 2 right, 3 up, 4 down
- `0x20`: SNES controller state changed, value = active-pressed button mask
- `0x30`: PS/2 mouse moved, value low = signed X delta, value high = signed Y delta
- `0x31`: PS/2 mouse buttons changed, value low bits 0/1/2 = left/right/middle
- `0x32`: mouse wheel, signed delta in value low, value high zero. Sign follows
  PS/2 (normally positive down/toward user); see firmware README for IDs.
- `0x7F`: adapter status/debug

Initial device ids:

- `0`: keyboard
- `1`: SNES controller 1
- `2`: SNES controller 2
- `3`: SNES controller 3
- `4`: SNES controller 4
- `5`: PS/2 mouse

## ATtiny861A Pin Budget

The ATtiny861A keeps the same 20-pin family footprint while giving enough flash
and SRAM for four controllers plus PS/2 device initialization.

Required signal groups:

- Host: latch, clock, data, ready
- PS/2 keyboard: clock, data
- PS/2 mouse: clock, data
- SNES: latch, clock, data1, data2, data3, data4
- Power and reset/programming pins

Prototype symbolic pin map in the first firmware:

- PB0: host latch input
- PB1: host clock input
- PB2: host data output
- PB3: host ready output
- PB4: PS/2 keyboard clock input
- PB5: PS/2 keyboard data input
- PA0: SNES latch output
- PA1: SNES clock output
- PA2: SNES controller 1 data input
- PA3: SNES controller 2 data input
- PA4: SNES controller 3 data input
- PA5: SNES controller 4 data input
- PA6: PS/2 mouse clock input
- PA7: PS/2 mouse data input

The ATtiny261A can still build reduced firmware by overriding the make
variables and trimming features, but the default target is now ATtiny861A.

## ATtiny861A PDIP-20 Prototype Pinout

This is the current prototype mapping for a 20-pin PDIP ATtiny261A/461A/861A
package. View is from the top of the chip, notch up.

```text
                 ATtiny861A PDIP-20

             +-----------------------+
 HOST_LATCH  | 1  PB0         PA0 20 | SNES_LATCH
 HOST_CLOCK  | 2  PB1         PA1 19 | SNES_CLOCK
 HOST_DATA   | 3  PB2         PA2 18 | SNES1_DATA
 HOST_READY  | 4  PB3         PA3 17 | SNES2_DATA
 +5V         | 5  VCC        AGND 16 | GND
 GND         | 6  GND        AVCC 15 | +5V
 KBD_CLK     | 7  PB4         PA4 14 | SNES3_DATA
 KBD_DATA    | 8  PB5         PA5 13 | SNES4_DATA
 spare       | 9  PB6         PA6 12 | MOUSE_CLK
 RESET/ISP   | 10 PB7         PA7 11 | MOUSE_DATA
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
- For first bring-up, removing the ATtiny861A and programming it in a TL866/XGecu
  programmer is simpler. Build `output/attiny/input_adapter_attiny861a.hex`, load
  that hex file in the programmer software, and leave fuses at their factory
  defaults for the first smoke test.

## Prototype Connections

Host-side adapter header:

```text
JRE8BOS host          ATtiny861A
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
PS/2 keyboard         ATtiny861A
------------          ----------
CLK            ---->  pin 7  PB4
DATA           ---->  pin 8  PB5
+5V            ---->  +5V
GND            ---->  GND
```

PS/2 mouse connector:

```text
PS/2 mouse            ATtiny861A
---------             ----------
CLK            ---->  pin 12 PA6
DATA           ---->  pin 11 PA7
+5V            ---->  +5V
GND            ---->  GND
```

Use pull-ups on all PS/2 clock and data lines. 4.7k to 10k is a reasonable
starting range for the prototype.

SNES controller ports:

```text
SNES port 1           ATtiny861A
-----------           ----------
pin 3 Latch    <----  pin 20 PA0
pin 2 Clock    <----  pin 19 PA1
pin 4 Data     ---->  pin 18 PA2
pin 1 +5V      ---->  +5V
pin 7 GND      ---->  GND

SNES port 2           ATtiny861A
-----------           ----------
pin 3 Latch    <----  pin 20 PA0
pin 2 Clock    <----  pin 19 PA1
pin 4 Data     ---->  pin 17 PA3
pin 1 +5V      ---->  +5V
pin 7 GND      ---->  GND

SNES port 3           ATtiny861A
-----------           ----------
pin 3 Latch    <----  pin 20 PA0
pin 2 Clock    <----  pin 19 PA1
pin 4 Data     ---->  pin 14 PA4
pin 1 +5V      ---->  +5V
pin 7 GND      ---->  GND

SNES port 4           ATtiny861A
-----------           ----------
pin 3 Latch    <----  pin 20 PA0
pin 2 Clock    <----  pin 19 PA1
pin 4 Data     ---->  pin 13 PA5
pin 1 +5V      ---->  +5V
pin 7 GND      ---->  GND
```

The firmware enables internal pull-ups on SNES data inputs. External pull-ups
can be added if the cable run or controller behavior looks noisy.

## Firmware Shape

Firmware lives under `src/firmware/Input/`.

The current firmware samples the actual host latch/clock levels during startup,
and incomplete host reads abort on latch release or timeout. This is intended to
prevent an initially high host latch from disabling SNES polling until the first
keyboard event; hardware revalidation is still required after flashing the new
image.

Windows AVR setup notes are in `docs/toolchains/AVR_TOOLCHAIN_WINDOWS.md`.

Build output is planned under `output/attiny/`:

- `input_adapter_attiny861a.elf`
- `input_adapter_attiny861a.hex`

Use `make attiny_input_adapter` after installing an AVR toolchain that provides
`avr-gcc` and `avr-objcopy`. Use `make attiny_input_adapter_program` only after
setting `ATTINY_AVRDUDE_PROGRAMMER` for the programmer in use; the default is
`usbasp`.

If programming with a TL866/XGecu programmer, only use `make
attiny_input_adapter`; then load the generated `.hex` manually in the programmer
software.

Main responsibilities:

- Use interrupt-on-change sampling for PS/2 keyboard and mouse clocks.
- Initialize the attached PS/2 keyboard and PS/2 mouse.
- Decode PS/2 set-2 keyboard make/break prefixes.
- Decode standard 3-byte PS/2 mouse movement/button packets.
- Periodically poll four SNES controller ports.
- Queue keyboard, mouse, and controller state-change messages.
- Serve queued messages through the host latch/clock/data protocol.

Current first pass:

- `adapter_protocol.h` defines the 32-bit message constants shared by the
  firmware plan.
- `input_adapter_attiny861.c` samples PS/2 keyboard clock falling edges from
  PB4/PCINT12 and PS/2 mouse clock falling edges from PA6/PCINT6. It accepts
  both set-2 `F0 xx` breaks and set-1 high-bit breaks for keyboards, reports
  PS/2 status bytes as adapter status messages, emits ASCII/control character
  messages through the US set-2 keymap in `ps2_keymap_us.c`, resets incomplete
  PS/2 frames after a timeout, polls four SNES controller ports, queues
  controller state changes, decodes standard PS/2 mouse movement and button
  packets, and shifts queued messages to the host.
- To keep the small adapter queue usable for console typing, translated
  console keys enqueue only `ADAPT_MSG_KEY_CHAR` and arrow keys enqueue
  `ADAPT_MSG_KEY_NAV`. Raw key down remains for other non-translated keys;
  key-up messages are emitted only for non-translated keys. Modifier releases
  update internal Shift/Ctrl state without queueing messages.
- This firmware is intentionally not part of the normal 6502 or Z80 builds. It
  has separate `make attiny_input_adapter` and
  `make attiny_input_adapter_program` targets.
- The default build targets ATtiny861A and is guarded at 8192 flash bytes.

Validated examples from Z80 hardware:

```text
INPUT status dev $00 val $00AA
INPUT char dev $00 val $000D <CR>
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
`src/drivers/driver_input_adapter.c` and is linked into both `UTILS\INPUT` and
`SYSTEM.BIN`.
The resident integration feeds translated keyboard character and navigation
messages into `console_getline()` while leaving the serial UART as a fallback
input path. It provides backspace, left/right cursor movement, and four
session-only up/down history entries. UART CSI arrow sequences normalize to the
same events. SD-backed history and Home/End/Delete are intentionally deferred.
Apps can poll adapter events through the resident C ABI: call
`app_input_poll(&event)` with an `os_input_event_t`. The call is nonblocking and
returns zero when no valid event is available. The event layout is identical to
the four-byte adapter message, so keyboard, mouse, and all four SNES ports use
one app-facing contract. `UTILS\INPUT api [count]` exercises this ABI path;
`UTILS\INPUT watch [count]` remains the lower-level transport diagnostic.
The system drains adapter messages into a small resident character queue so raw
key down/up messages do not block later character messages. Controller messages
are ignored by the shell; apps can read them through `app_input_poll()`, while
higher-level controller policy stays app-local.
Normal system builds include this resident adapter path. If the adapter is not
connected and the host `ADAPT_READY` line floats/asserts, resident polling backs
off after repeated idle/all-high messages so serial input still behaves normally.
Rebooting reenables resident adapter polling.

## First Host Tests

Build fresh SD-card files after changing the adapter code:

```text
make z80
make 6502
```

The current test commands are:

- `UTILS\INPUT`: ATtiny host protocol test. This clocks 32-bit messages from the
  adapter through `ADAPT_LATCH`, `ADAPT_CLOCK`, `ADAPT_DATA`, and
  `ADAPT_READY`.
  - `utils\input watch [count]`: print all queued messages.
  - `utils\input chars [count]`: print only translated character/control messages.
  - `utils\input snes [count]`: print only SNES controller state changes, including
    button names.
  - `utils\input mouse [count]`: print only PS/2 mouse movement/button messages.
  - `utils\input lines`: show host `ready` and `data` line state.

Recommended ATtiny smoke-test order:

1. Program the ATtiny with `output/attiny/input_adapter_attiny861a.hex`.
2. Power the adapter and host from the same ground reference.
3. Boot JRE8BOS with the freshly built `UTILS\INPUT.COM`.
4. Run `utils\input lines`.
   - Expected idle shape after reset: `ready 0`.
   - `data` may be either 0 or 1 when no message is active.
5. Press and release a PS/2 key, then run `utils\input`.
   - Expected translated key message: `INPUT char dev $00 val $00xx`.
   - Non-translated keys may produce raw key down/up messages.
6. Press or release a SNES button, then run `utils\input`.
   - Expected controller message: `INPUT snes dev $01 val $xxxx` through
     `INPUT snes dev $04 val $xxxx`.
7. Run `utils\input watch 20` while pressing keys or controller buttons.
   - The command prints 20 queued adapter messages and then returns to the
     shell.
8. Run `utils\input chars 20` while typing simple keys.
   - Expected examples include `'a'`, `<CR>`, `<BS>`, and shifted letters.
9. With a PS/2 mouse connected on PA6/PA7 at reset, run `utils\input mouse 20` and
   move/click the mouse.
   - Expected examples include `INPUT mouse move dev $05 ...` and
     `INPUT mouse btn dev $05 ...`.

If `utils\input watch 20` appears to wait forever, the adapter is not asserting
`ADAPT_READY` or no input events are being queued. Run `utils\input lines` first to
confirm the ready line and wiring.
