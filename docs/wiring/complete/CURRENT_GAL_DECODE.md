# Current GAL Decode

Active sources:

- 6502: `src/firmware/IO/6502/6502Decoder.PLD`
- Z80: `src/firmware/IO/Z80/Z80Decoder.PLD`

Both CPU GALs are now combinational decoders. The ATF1504AS MMU owns
`ROM_DISABLED`, `BANK_EN`, and the five-bit SRAM bank register.

## 6502 Rebuild Decode

Inputs are PHI2, R/W, A15-A5, and `ROM_DISABLED` from the MMU. Outputs are
`/OE`, `/WE`, `/RAM_SEL`, `/ROM_SEL`, `/MEMCTL_CS`, `/UART_CS`, `/GPIO_CS`, and
`/VERA_CS`. The memory selects feed the MMU rather than the memory chips.
`PHI2` here means the raw system clock connected to W65C02S pin 37, not the
delayed `PHI2O` output on CPU pin 39. Address-only peripheral selects settle
before `/OE` or `/WE`; the strobes are qualified by raw `PHI2` and `R/W`.

- `$FE00-$FE1F`: MMU control
- `$FE20-$FE3F`: 16550 UART
- `$FE40-$FE4F`: 8255 PPI 1 after external 74HC138 decoding
- `$FE50-$FE5F`: 8255 PPI 2 after external 74HC138 decoding
- `$FE60-$FE7F`: VERA
- `$FE80-$FEFF`: reserved/open bus

At reset, SRAM is selected at `$0000-$7FFF` and ROM at `$8000-$FDFF` plus
`$FF00-$FFFF`; the entire `$FE00` page is excluded. Writing D0=1 to `$FE00`
sets MMU `ROM_DISABLED`, after which SRAM occupies all non-I/O addresses.

See `../../completed/6502_MINIMAL_BRINGUP.md` for the pin-level wiring plan.

## Z80 Decode

The Z80 reset map remains ROM at `$0000-$7FFF` and RAM at `$8000-$FFFF`.
Its I/O slots are `$00` MMU control, `$20` 16550, `$40` 8255, and `$60` VERA,
with `$80`, `$A0`, and `$C0` decoded spares. `ROM_DISABLED` feeds back from the
MMU, giving RAM across the full 64 KiB after ROM reclaim.

## MMU Split

Both platforms use a 16 KiB bank window at `$4000-$7FFF`. Outside the enabled
window, CPU A14/A15 select fixed SRAM banks 0-3. Inside it, MMU D1-D5 select any
of 32 physical banks. D6 enables the window, and D0 sets ROM-disabled state.
Reset clears all state.
