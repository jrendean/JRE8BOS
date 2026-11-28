# 6502 Minimal Bring-Up: 16550, VERA, and 512 KiB MMU

Status: complete and validated on the manufactured 6502 PCB.

This was the wiring target for the rebuilt 6502 system. The first
milestone contains the 65C02, ROM, 512 KiB SRAM, 6502 decode GAL, ATF1504AS MMU,
16550 UART, and VERA with SD. The 8255 and ATtiny input controller are reserved
but are not required for bring-up.

## Address Map

| CPU address | Reset | After ROM disable |
|---|---|---|
| `$0000-$3FFF` | fixed SRAM | fixed SRAM |
| `$4000-$7FFF` | fixed SRAM; bank window when enabled | same |
| `$8000-$FDFF` | ROM | fixed SRAM |
| `$FE00-$FE1F` | MMU control, mirrored | MMU control, mirrored |
| `$FE20-$FE3F` | 16550, registers selected by A0-A2 | same |
| `$FE40-$FE4F` | 8255 PPI 1 | selected by 74HC138 `/Y0` |
| `$FE50-$FE5F` | 8255 PPI 2 | selected by 74HC138 `/Y1` |
| `$FE60-$FE7F` | VERA, registers selected by A0-A4 | same |
| `$FE80-$FEFF` | reserved/open bus | same |
| `$FF00-$FFFF` | ROM, including vectors | fixed SRAM |

### 74HC138 split for the two 8255s

The GAL's `/GPIO_CS` covers the complete `$FE40-$FE5F` block. Split that
active-low select with one 74HC138 as follows:

| 74HC138 pin/signal | Connection |
|---|---|
| `A` (pin 1) | CPU `A4` |
| `B` (pin 2) | GND |
| `C` (pin 3) | GND |
| `/G2A` (pin 4) | GAL `/GPIO_CS` (pin 17) |
| `/G2B` (pin 5) | GND |
| `G1` (pin 6) | +5 V |
| `/Y0` (pin 15) | PPI 1 `/CS` (`$FE40-$FE4F`) |
| `/Y1` (pin 14) | PPI 2 `/CS` (`$FE50-$FE5F`) |

Connect CPU `A0` and `A1` directly to both 8255 register-select inputs. CPU
`A2` and `A3` are intentionally not decoded, so each four-register 8255 is
mirrored four times inside its 16-byte range. Connect GAL `/OE` to both 8255
`/RD` inputs and GAL `/WE` to both `/WR` inputs. Connect the active-high system
reset to both 8255 `RESET` inputs; it must be low during normal operation.

Do not use `/GPIO_CS` on the 74HC138 active-high `G1` input. It is active low,
so it belongs on either active-low enable input (`/G2A` above).

The high I/O page stays at `$FE00`. Moving it low would consume the same GAL
address inputs, disturb the linker maps, and provide no bring-up benefit. Slot
numbers now match the Z80 machine: control `00`, UART `20`, GPIO `40`, VERA `60`.

The MMU control byte is common across both machines:

- D0: set `ROM_DISABLED` (set-only until reset)
- D1-D5: SRAM bank 0-31
- D6: enable the `$4000-$7FFF` bank window
- D7: reserved; write zero

## Decode GAL Connections

Burn `src/firmware/IO/6502/6502Decoder.PLD` into the GAL22V10.

| GAL pin | Signal | Connect to |
|---:|---|---|
| 1 | PHI2 | raw system clock also connected to W65C02S pin 37 |
| 2 | R/W | 65C02 R/W |
| 3-11 | A15-A7 | corresponding CPU address lines |
| 13-14 | A6-A5 | corresponding CPU address lines |
| 15 | ROM_DISABLED | MMU PLCC17 / adapter DIP15 |
| 16 | /VERA_CS | VERA /CS |
| 17 | /GPIO_CS | leave open until 8255 is fitted |
| 18 | /UART_CS | 16550 `/CS2`; tie its `CS0` and `CS1` selects high |
| 19 | /MEMCTL_CS | MMU PLCC44 / adapter DIP40 |
| 20 | /ROM_SEL | MMU PLCC41 / adapter DIP37 |
| 21 | /RAM_SEL | MMU PLCC2 / adapter DIP1 |
| 22 | /WE | SRAM /WE, device writes, MMU PLCC43 / adapter DIP39 |
| 23 | /OE | ROM/SRAM /OE and device reads |

Do not connect GAL `/RAM_SEL` or `/ROM_SEL` directly to memory chip enables.
The MMU must sit between the GAL and the memories.

## MMU and Memory Connections

Burn `src/firmware/MMU/Common/JRE8MMU.PLD` into the ATF1504AS. This shared MMU
image is used by both the 6502 and Z80 machines.

- CPU D0-D6 go to MMU PLCC6, 8, 9, 11, 39, 14, and 16.
- CPU A14/A15 go to MMU PLCC4/5; `/RESET` goes to PLCC37.
- MMU `SRAM_A14-A18` go to the 512 KiB SRAM high address pins.
- CPU A0-A13 go directly to SRAM A0-A13.
- `SRAM_CE_N` (PLCC25) goes to SRAM `/CE`; `ROM_CE_N` (PLCC26) to ROM `/CE`.
- CPU A0-A14 go directly to the 32 KiB ROM address pins.
- GAL `/OE` goes to both memory `/OE` pins; GAL `/WE` goes only to SRAM `/WE`.

Fit 0.1 uF decoupling at every IC. With the PLCC44-to-DIP40 adapter, PLCC23 is
skipped, so PLCC3, 15, and 35 must all be powered. Leave JTAG accessible.

The decoder GAL must use the raw system `PHI2` clock connected to W65C02S pin
37. Do not connect GAL pin 1 to the delayed `PHI2O` output on CPU pin 39. The
delay through `PHI2O`, especially its falling edge, can extend `/OE` and `/WE`
past the real CPU cycle boundary and cause incorrect or duplicate peripheral
register accesses.

## 16550 and VERA

Connect the 16550 D0-D7 and A0-A2 directly, `/UART_CS` to its active chip
select, GAL `/OE` to `/IOR`, and GAL `/WE` to `/IOW`. Leave
interrupts disconnected for polling bring-up. Firmware uses divisor 3, 8-N-1,
FIFO enabled, and RTS asserted, assuming the Z80 system's UART reference clock.

Connect VERA D0-D7, A0-A4, `/VERA_CS`, `/OE`, and `/WE`. The SD path uses
`$FE7E/$FE7F`, so wire all five VERA register-address bits.

## Bring-Up Order

1. Fit CPU, reset, clock, GAL, CPLD, ROM, and SRAM. Confirm reset vectors come
   from ROM at `$FFFA-$FFFF`.
2. Verify ROM selects on high-half reads and SRAM selects on low-half cycles;
   neither memory may select in `$FE00-$FEFF`.
3. Write `$01` to `$FE00`. Confirm `ROM_DISABLED` latches high, high memory
   becomes SRAM, and reset clears it.
4. Verify bank debug outputs before SRAM tests. `$41 | (bank << 1)` enables and
   selects a bank in `$4000-$7FFF`.
5. Fit the 16550 and obtain the ROM monitor over serial.
6. Fit VERA, verify text, then load `STAGE0.BIN` and `SYSTEM.BIN` from SD.
7. Run `BANK.COM`; add the 8255 and ATtiny only after repeatable bring-up.

## 8255 bring-up

Start with the external port connectors disconnected. `DEBUG.COM` can exercise
the PPIs without depending on the LCD, LED, or input-adapter drivers, which are
separate software layers.

After reset, both 8255s should have all three ports configured as inputs. Run
`UTILS\DEBUG REG` and scope `/Y0` and `/Y1`: only `/Y0` should pulse while the
PPI1 line is printed, and only `/Y1` while the PPI2 line is printed.

Configure PPI1 for mode 0 with only Port A as an output (`$8B` leaves Port B
and both halves of Port C as inputs), write a recognizable pattern, and read it
back. This is safe with the normal LCD/adapter wiring still attached:

```text
A:\>UTILS\DEBUG WRITE $FE43 $8B
A:\>UTILS\DEBUG WRITE $FE40 $55
A:\>UTILS\DEBUG DUMP $FE40 1
```

Repeat for PPI2:

```text
A:\>UTILS\DEBUG WRITE $FE53 $8B
A:\>UTILS\DEBUG WRITE $FE50 $A5
A:\>UTILS\DEBUG DUMP $FE50 1
```

The first test should show `55`; the second should show `A5`, and the
corresponding Port A pins should carry those bit patterns. If both PPIs
respond together, check CPU `A4` at 74HC138 `A`. If neither responds, first
check the three enables and GAL `/GPIO_CS`. If the correct PPI selects but the
wrong register changes, check CPU `A0/A1` at the 8255s. If writes work but reads
do not (or vice versa), check GAL `/WE` and `/OE` respectively.

PPI1 now drives the shared HD44780 LCD and ATtiny input-adapter paths. PPI2 is
still optional and currently has no resident consumer. The two utility LEDs are
driven by 16550 MCR outputs rather than either 8255.
