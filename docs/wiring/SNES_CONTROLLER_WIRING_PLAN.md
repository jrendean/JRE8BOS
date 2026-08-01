# SNES Controller Wiring Plan

Date: 2026-08-01
Project: JRE8BOS
Status: first polling app implementation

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

## Z80 8255 Test Wiring

The first `SNES.COM` app uses the 8255 as a simple synchronous GPIO device:

- 8255 PB4 -> SNES latch, connector pin 3
- 8255 PB5 -> SNES clock, connector pin 2
- 8255 PC0 <- SNES data, connector pin 4
- +5V -> connector pin 1
- GND -> connector pin 7

The app configures the 8255 with Port B as output and Port C low as input. Latch
and clock are actively driven by the host; data is read from the controller.

## 6502 VIA Test Wiring

The first 6502 app-local mapping uses VIA2 Port B so it does not collide with
the current LCD use of VIA2 Port A:

- VIA2 PB1 -> SNES latch, connector pin 3
- VIA2 PB2 -> SNES clock, connector pin 2
- VIA2 PB3 <- SNES data, connector pin 4
- +5V -> connector pin 1
- GND -> connector pin 7

This is an app-local test mapping. Revisit before making controller input
resident.

## App

`SNES.COM` reads one controller and prints an active-pressed 16-bit mask plus
button names:

```text
A>SNES
SNES $0001 B
```

`SNES WATCH [count]` repeats for a finite number of samples. The default is 20.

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
