# SNES Controller Wiring Plan

Date: 2026-08-01
Project: JRE8BOS
Status: ATtiny adapter ports validated; direct polling app retired

## Connector

SNES controller connector, front view of the console-side socket:

```text
/---------------------
| 7  6  5 | 4  3  2  1
\---------------------
```

Common pinout:

- Pin 1: +5V
- Pin 2: Clock
- Pin 3: Latch
- Pin 4: Data
- Pin 7: GND

Pins 5 and 6 are unused for the basic controller.

## Retired Z80 8255 Test Wiring

The retired direct `SNES.COM` app used the 8255 as a simple synchronous GPIO
device:

- 8255 PB4 -> SNES latch, connector pin 3
- 8255 PB5 -> SNES clock, connector pin 2
- 8255 PC0 <- SNES data, connector pin 4
- +5V -> connector pin 1
- GND -> connector pin 7

The app configured the 8255 with Port B as output and Port C low as input. Latch
and clock were actively driven by the host; data was read from the controller.

## Retired 6502 VIA Test Wiring

The first 6502 app-local mapping used VIA2 Port B so it did not collide with
the current LCD use of VIA2 Port A:

- VIA2 PB1 -> SNES latch, connector pin 3
- VIA2 PB2 -> SNES clock, connector pin 2
- VIA2 PB3 <- SNES data, connector pin 4
- +5V -> connector pin 1
- GND -> connector pin 7

This was an app-local test mapping. The current controller direction is the
ATtiny input adapter.

## App And Adapter Direction

`SNES.COM` has been removed from normal builds. `INPUT.COM` is now the adapter
diagnostic for PS/2 keyboard and SNES controller events.

```text
A>INPUT SNES
INPUT snes dev $01 val $0008 START
```

`INPUT SNES [count]` prints only SNES controller state-change messages for
adapter device ids `$01` through `$04`. The default count is 20.

Button bit order:

- bit 0: B
- bit 1: Y
- bit 2: Select
- bit 3: Start
- bit 4: Up
- bit 5: Down
- bit 6: Left
- bit 7: Right
- bit 8: A
- bit 9: X
- bit 10: L
- bit 11: R

The ATtiny861A input adapter firmware supports four SNES controller ports
through `INPUT.COM`. That path uses the 32-bit latch/clock/data adapter message
protocol and is the likely resident/game-input direction. Expose controller
state through an OS vector only after a game or resident input API needs it.
