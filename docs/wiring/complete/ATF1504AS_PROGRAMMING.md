# ATF1504AS Programming Notes

This captures the working programming path for the ATF1504AS PLCC44 memory CPLD.
The shared WinCUPL project source is
`src/firmware/MMU/Common/JRE8MMU.PLD`. Both CPU families use the same MMU
equations, pinout, JEDEC, and SVF; their CPU-local GALs adapt the bus interface.

## Working Tool Flow

1. Compile the target `*MMU.PLD` with WinCUPL2.
2. Generate the `.JED` file from the WinCUPL build.
3. Use ATMISP7 to convert the `.JED` file into an `.SVF` file.
4. Program the `.SVF` over JTAG using OpenOCD and an FT232H USB adapter.

Validated Windows tool locations:

```text
C:\WinCUPL2\WinCUPL.exe
C:\ATMISP7\ATMISP.exe
C:\JRE8BOS-Tools\openocd\bin\openocd.exe
C:\JRE8BOS-Tools\openocd\openocd\scripts\interface\ftdi\um232h.cfg
C:\JRE8BOS-Tools\zadig\zadig-2.9.exe
```

`C:\Xgpro\Xgpro.exe` is used elsewhere for GAL, EEPROM/ROM, and ATtiny
programming. It is not the validated ATF1504AS programming path.

The working adapter path uses an FT232H USB-serial adapter. On Windows, use
Zadig to replace the FTDI COM-port driver with WinUSB for the adapter interface:

- Zadig: https://zadig.akeo.ie/

Reference that led to the OpenOCD/SVF approach:

- https://www.hackup.net/2020/01/erasing-and-programming-the-atf1504-cpld/

That reference uses ATMISP7 to convert JED to SVF and then plays the SVF through
OpenOCD over an FTDI JTAG adapter. It also notes a possible recovery path for
used parts whose JTAG interface has been disabled, using OE1/Vpp and a 12 V erase
setup. Do not use the 12 V recovery path unless intentionally recovering a locked
part and the adapter wiring has been checked.

## OpenOCD Command

Known-working command shape:

```powershell
Set-Location src\firmware\MMU\Common

C:\JRE8BOS-Tools\openocd\bin\openocd.exe `
  -s C:\JRE8BOS-Tools\openocd\openocd\scripts `
  -f interface/ftdi/um232h.cfg `
  -c "adapter speed 400" `
  -c "transport select jtag" `
  -c "jtag newtap ATF1504AS tap -irlen 3 -expected-id 0x0150403f" `
  -c init `
  -c "svf -progress JRE8MMU.svf" `
  -c "sleep 200" `
  -c shutdown
```

Notes:

- The expected JTAG ID for the ATF1504AS in this setup is `0x0150403f`.
- Use `adapter speed 400` for the known-good starting speed.
- A GDB-services warning from OpenOCD is not meaningful for this SVF-only use.
- If OpenOCD reports that the SVF had zero commands, the file likely was not a
  real programming SVF or ATMISP7 did not export the expected operation.

## WinCUPL Project Notes

The current project file is `src/firmware/MMU/Common/JRE8MMU.wcp`.

Current project assumptions:

- Device family: `ATF1504AS`
- Package: `44-PLCC`
- Device option: `JTAG`
- The PLD file contains the concrete device line:
  `Device F1504ISPPLCC44;`

The PLCC44 draft keeps JTAG pins unused by the logic:

- pin 7: TDI
- pin 13: TMS
- pin 32: TCK
- pin 38: TDO

Power pins are not assigned in the PLD:

- VCC: 3, 15, 23, 35
- GND: 10, 22, 30, 42

## PLCC44 In 40-Pin DIP Adapter

The PLCC44-to-40-pin DIP adapter does not preserve a one-to-one pin number map.
The adapter being used drops PLCC44 pins 1, 12, 23, and 34, then numbers the
remaining PLCC pins in order onto the 40-pin DIP body.

Adapter convention:

- DIP pin 1 maps to PLCC pin 2.
- DIP pin 2 maps to PLCC pin 3.
- PLCC pins 1, 12, 23, and 34 are not connected to DIP pins.
- DIP pin 39 maps to PLCC pin 43.
- DIP pin 40 maps to PLCC pin 44.

ASCII orientation note, top view with DIP notch up:

```text
              40-pin DIP adapter, top view

         .-------------------------------------.
   DIP1 -| PLCC2                         PLCC44 |- DIP40
   DIP2 -| PLCC3                         PLCC43 |- DIP39
   DIP3 -| PLCC4                         PLCC42 |- DIP38
        .................................
  DIP10 -| PLCC11                        PLCC35 |- DIP31
         |   PLCC12 skipped        PLCC34 skipped |
  DIP11 -| PLCC13                        PLCC33 |- DIP30
        .................................
  DIP20 -| PLCC22                        PLCC24 |- DIP21
         |   PLCC23 skipped                     |
         '-------------------------------------'
```

Full adapter mapping:

```text
DIP  PLCC    DIP  PLCC    DIP  PLCC    DIP  PLCC
---  ----    ---  ----    ---  ----    ---  ----
 1     2      11    13     21    24     31    35
 2     3      12    14     22    25     32    36
 3     4      13    15     23    26     33    37
 4     5      14    16     24    27     34    38
 5     6      15    17     25    28     35    39
 6     7      16    18     26    29     36    40
 7     8      17    19     27    30     37    41
 8     9      18    20     28    31     38    42
 9    10      19    21     29    32     39    43
10    11      20    22     30    33     40    44

Skipped PLCC pins: 1, 12, 23, 34
```

MMU signal mapping through this adapter:

```text
Signal          PLCC pin  DIP pin  Notes
--------------  --------  -------  -------------------------------
unused               1       --      skipped by this adapter
GAL_RAM_SEL_N       2        1      input from CPU GAL RAM decode
VCC                 3        2
A14                 4        3      verified prototype/final mapping
A15                 5        4      verified prototype/final mapping
D0                  6        5
TDI                 7        6      JTAG
D1                  8        7
D2                  9        8
GND                10        9
D3                 11       10
unused              12       --      skipped by this adapter
TMS                13       11      JTAG
D5                 14       12
VCC                15       13
D6                 16       14
ROM_DISABLED       17       15
SRAM_A14           18       16
SRAM_A15           19       17
SRAM_A16           20       18
SRAM_A17           21       19
GND                22       20
VCC                23       --      skipped by this adapter
SRAM_A18           24       21
SRAM_CE_N          25       22      output to SRAM /CE
ROM_CE_N           26       23      output to ROM /CE
BANK_WINDOW        27       24
BANK_EN            28       25
RAMB0              29       26
GND                30       27
RAMB1              31       28
TCK                32       29      JTAG
RAMB2              33       30
unused              34       --      skipped by this adapter
VCC                35       31
RAMB4              36       32
RESET_N            37       33
TDO                38       34      JTAG
D4                 39       35
RAMB3              40       36
GAL_ROM_SEL_N      41       37      input from CPU GAL ROM decode
GND                42       38
MEMCTL_WR_N        43       39
MEMCTL_CS_N        44       40
```

The `JRE8MMU.PLD` revision 10 source avoids logic signals on the skipped PLCC pins.
For Z80 integration, PLCC43/DIP39 is the raw CPU `/WR` signal and PLCC44/DIP40
is the CPU GAL memory-control select. The CPLD derives its register clock from
those two signals, so the registers only capture on selected writes.

Revision 10 is the PCB-1 banking build: D0 sets `ROM_DISABLED`, D1-D5 select the
16 KiB SRAM bank, and D6 explicitly enables the bank window. Revision 10 keeps
the verified A14/A15 mapping from revision 09: PLCC4/DIP3 is CPU A14, and
PLCC5/DIP4 is CPU A15. If these inputs are reversed, the intended
`$4000-$7FFF` bank window decodes as `$8000-$BFFF`, which can page out the
resident Z80 system immediately when the window is enabled.

The memory-select naming is directional:

- `GAL_RAM_SEL_N` and `GAL_ROM_SEL_N` are CPLD inputs from the CPU GAL.
- `SRAM_CE_N` and `ROM_CE_N` are CPLD outputs to the memory chips.

Do not swap those roles on the PCB. A board that routes SRAM `/CE` to
`GAL_RAM_SEL_N` cannot be repaired purely by changing the MMU PLD, because
PLCC pin 2 / DIP pin 1 is fitted as a dedicated input and cannot drive SRAM
`/CE`. ROM `/CE` on `GAL_ROM_SEL_N` may be individually salvageable because
PLCC pin 41 is an I/O macrocell, but the SRAM side still needs a wiring fix.

The matching Z80 `BANK.COM` bring-up command keeps `bank diag` read-only and
defaults to app banks `$08-$1F`, skipping fixed-image banks `$00-$03` and
OS-reserved banks `$04-$07`. Use it before any write test. `bank write` is the
simple one-byte write/read/restore probe.
`bank verify` is the stronger multi-offset write/read/restore probe; use
`bank verify $04 $1C` to test banks `$04-$1F`.

The optional debug outputs `BANK_WINDOW`, `BANK_EN`, and `RAMB0-RAMB4` may be
left unconnected on PCB 1. They remain named in the PLD to keep the first PCB
build easy to compare with the validated prototype.

PLCC pin 23 is still a skipped VCC pin on this adapter, so for adapter-based
prototype testing make sure the reachable VCC pins 3, 15, and 35 are powered and
well decoupled. A future PCB with a real PLCC44 socket should wire all VCC and
GND pins normally.
