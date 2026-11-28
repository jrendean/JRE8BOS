# Real-Time Clock Plan

Status: completed core RTC/I2C/date-time and RTC-backed FAT timestamps, with
hardware acceptance. The 2026-11-28 Z80 detection regression is resolved per
user testing; PB1 SDA-drive and PC2 SDA-sense wires were suspected swapped.
No RTC software change was needed. The RTC is currently attached only to Z80;
6502 absence with its current wiring is expected.

Keep the two SDA roles distinct: PB1 drives 74LS07 input 2A, while PC2 senses
the actual RTC SDA bus after the buffer. The user suspects the earlier swap;
the exact cause was not independently measured. This report confirms restored
operation, not fresh battery-retention or FAT-timestamp regression tests.
See [work status](../WORK_STATUS.md).

## Decision

Use an MCP7940N as the first JRE8BOS real-time clock. The previously selected
DS1306 is no longer readily obtainable. The MCP7940N is an in-production,
5V-compatible, 8-pin I2C clock/calendar with two alarms, digital crystal
trimming, power-fail and power-restoration timestamps, and 64 bytes of
battery-backed SRAM.

The MCP7940N requires an open-drain I2C bus. A normal 8255 has push-pull outputs
and cannot independently release one output bit, so do not connect its outputs
directly to SDA or SCL. Use two sections of a 74LS07 open-collector buffer for
the drive-low paths and use separate 8255 input bits to observe the actual bus
levels. This adds one inexpensive shared logic package but gives the 6502, Z80,
and future 8088/8086 boards the same electrically correct I2C interface.

Do not substitute an MCP7940M. It has the same basic calendar, alarms, trimming,
and 64-byte SRAM, but pin 3 is NC rather than VBAT. It has no automatic battery
switchover, does not retain its SRAM or time when system power is removed, and
does not provide the MCP7940N power-fail timestamps.

## Recommended MCP7940N Wiring

Assumes the 8-pin PDIP MCP7940N, a 40-pin DIP 8255, a 5V host logic domain, and
one 14-pin DIP 74LS07 powered from the same 5V supply. The physical pin mapping
below has been checked against the current PPI1 software allocation.

```text
8255 and buffer                     MCP7940N PDIP pin
---------------------------------   ------------------------------
PB0 pin 18 -> 74LS07 1A pin 1
74LS07 1Y pin 2 ------------------ 6 SCL
PC3 pin 17 <---------------------- 6 SCL bus-level sense

PB1 pin 19 -> 74LS07 2A pin 3
74LS07 2Y pin 4 ------------------ 5 SDA
PC2 pin 16 <---------------------- 5 SDA bus-level sense

+5V ------------------------------ 8 VCC
GND ------------------------------ 4 VSS
CR2032 positive ------------------ 3 VBAT
CR2032 negative ------------------ GND

32.768kHz crystal ---------------- 1 X1 and 2 X2
Optional RTC_MFP <---------------- 7 MFP (open drain; fit a pull-up)

+5V ----------------------------- 74LS07 pin 14
GND ----------------------------- 74LS07 pin 7
```

Fit these supporting components:

- 4.7k pull-ups from SCL and SDA to the main +5V rail. These are suitable for
  the short, low-speed board bus; verify rise time if the bus is extended.
- 10k pull-ups from the two 8255 output pins to +5V, on the input side of the
  74LS07. They keep both buffer outputs released while the 8255 is reset and its
  ports are inputs.
- A 0.1uF ceramic decoupling capacitor at both the MCP7940N and 74LS07 supply
  pins.
- A 32.768kHz tuning-fork crystal specified for 6pF to 9pF load capacitance. For
  the installed 6pF crystal, fit **10pF from X1 pin 1 to ground** and **8.2pF
  from X2 pin 2 to ground**. Microchip's 6pF reference values are 10pF and 8pF;
  8.2pF is the normal stocked replacement for 8pF. The tested 10pF/10pF pair
  also starts successfully, but 10pF/8.2pF is the documented starting point.
  Place the crystal and both capacitors immediately beside X1/X2.
- A 10k pull-up from MFP pin 7 to +5V if its alarm, square-wave, or GPIO
  function is used.
- Tie unused 74LS07 inputs to ground and leave their outputs disconnected. Do
  not parallel unused outputs onto the bus.

The 74LS07 is noninverting: writing a zero to PB0 or PB1 pulls the corresponding
bus line low, and writing a one releases it. Software must never attempt to
drive an I2C line high. Reading PC2 and PC3 reports the actual SDA and SCL
levels, allowing ACK sampling, stuck-bus detection, and a future reusable I2C
implementation.

Connect I2C pull-ups to switched main +5V, not to the coin cell. The MCP7940N
automatically maintains the clock and SRAM from VBAT while main power is absent;
the host accesses it again after main power returns. The MCP7940N has no trickle
charger, so a normal CR2032 is appropriate.

## Board and Platform Integration

Reserve these logical signals on future CPU/I/O boards:

```text
I2C_SCL_DRIVE, I2C_SDA_DRIVE, I2C_SCL_SENSE, I2C_SDA_SENSE
optional: RTC_MFP
```

For the currently planned 8255 allocation, use PB0 and PB1 as the two drive
signals and PC3 and PC2 as the corresponding sense signals. The former DS1306
CE assignment on PB2 is no longer required and remains available for another
peripheral. Keep the existing PC0/PC1 input-adapter and PC5-PC7 LCD allocations
unchanged.

This allocation matches 8255 control word `0x81`: Port B is output, lower Port C
is input, and upper Port C is output. The resident input-adapter initialization
must leave PB0/PB1 high so the 74LS07 releases both bus lines; the I2C platform
adapter must leave PB4/PB5 low when it takes ownership of the shared Port B
latch. Both conditions are implemented by the initial software below.

Treat this as a small board-level I2C bus rather than an RTC-only electrical
interface. Other low-speed 5V-compatible I2C peripherals may share SDA and SCL,
provided their addresses do not conflict and total bus capacitance remains
within the chosen timing and pull-up limits. The RTC itself does not require a
dedicated address-decoder slot or wait states.

On another GPIO device that provides true open-drain outputs, or individual
direction control suitable for emulating them, the external 74LS07 may be
omitted. Preserve the logical drive-low/release and sense callbacks so the
shared I2C and RTC drivers remain independent of the hardware implementation.

## Initial Software

The first bit-banged I2C layer is implemented in `src/drivers/i2c.c`. Its
platform callbacks are
expressed as drive-low, release, and read operations rather than ordinary
push-pull zero/one writes. Begin at approximately 100kHz or slower; RTC access
does not benefit from operating near the MCP7940N 400kHz limit.

The I2C layer provides:

1. START, repeated-START, STOP, byte write, byte read, ACK, and NACK;
2. timeouts while waiting for a released bus line to become high;
3. bus recovery by releasing SDA and pulsing SCL up to nine times before STOP;
4. a neutral interface that is not tied to the MCP7940N register map.

The 6502 hardware bring-up found that the MCP7940N needs more low-phase data
setup margin than the first implementation allowed. The validated byte receiver
waits after SCL falls and assembles incoming bits directly into caller storage;
this also avoids a cc65 temporary-lifetime problem across indirect GPIO callback
calls. `I2C.COM` verifies both repeated-START and STOP/START reads against a
saved/restored `$A5` SRAM pattern.

The MCP7940N driver in `src/drivers/rtc_mcp7940n.c` now:

1. probes the 7-bit I2C address `0x6F` without making RTC absence fatal;
2. starts the oscillator with the seconds-register `ST` bit when setting a date;
3. enables battery backup with `VBATEN` when setting a date;
4. inspects oscillator and power-fail status before accepting the stored time;
5. exposes `PWRFAIL` to callers; setting a new date writes `RTCWKDAY`, which the
   device defines as acknowledgement that clears `PWRFAIL` and its timestamps;
   timestamp reporting before that action remains follow-on work;
6. reads and writes the BCD calendar registers and validates all field ranges;
7. exposes a CPU-independent date-time structure to the app;
8. supports independent 24-hour time setting while preserving the calendar;
9. leaves alarms and calibration for later work.

The OS continues to boot without an RTC or with an invalid RTC value. `DATE.COM`
displays or sets the calendar and 24-hour time on demand. `I2C.COM` in `UTILS`
contains the line-state, address-scan, SRAM, phase-read, and raw MFP diagnostics.
File-creation/write helpers can replace their fixed placeholder timestamps once
they are connected to the valid RTC time. Poll the clock on demand initially;
MFP is not required for normal date/time operation.

## Validated Bring-Up Status

The RTC milestone is complete and hardware-validated on the 6502 board:

- the buffered bus idles high and independently drives/senses SCL and SDA;
- the address scan finds only the MCP7940N at 7-bit address `$6F`;
- repeated-START and STOP/START SRAM reads both return the written `$A5` test
  byte, and the diagnostic restores the original SRAM byte;
- date setting writes and verifies `ST`, enables `VBATEN`, clears the acknowledged
  `PWRFAIL` condition, and waits for `OSCRUN`;
- date and independent 24-hour time display/set operations work while preserving
  the other half of the calendar;
- MFP GPIO high/low and 1, 4096, 8192, and 32768Hz square-wave selections work;
- `DATE.COM` contains user-facing RTC functions, while `UTILS/I2C.COM` owns bus,
  SRAM, phase, and raw-MFP diagnostics;
- complete 6502 and Z80 builds and memory-map validations pass.

Power-fail timestamp reporting, alarms, and calibration are optional feature
extensions rather than blockers for the completed RTC/date-time milestone.
FAT integration is also complete: valid RTC date/time supplies create/update
operations with the existing `1980-01-01 00:00` fallback whenever the RTC is
absent, stopped, unset, invalid, or unreadable.

## Pre-Power and Bring-Up Checks

Before inserting the RTC, verify continuity and confirm there is no connection
from either I2C bus line to the coin-cell positive terminal. With the system
powered and the RTC disconnected, SCL and SDA should both measure near +5V. A
low idle line means the 74LS07 input is low, the drive/sense wiring is crossed,
or the bus is shorted; do not insert the MCP7940N until both lines release.

After inserting the RTC:

1. Confirm MCP7940N pin 8 is +5V, pin 4 is ground, and pin 3 is approximately
   the coin-cell voltage.
2. Run `DATE /T`. `RTC not found` indicates missing ACK/address wiring;
   `I2C bus error` indicates a stuck line or missing sense connection.
3. On a fresh part, run `DATE` and enter a date. This sets `ST`, enables
   `VBATEN`, and stores the date while preserving a valid existing time. Setting
   the date also acknowledges and clears any latched power-fail timestamps.
   `DATE: oscillator not running` means the register write succeeded but
   `OSCRUN` did not assert; inspect the crystal, load capacitors, leakage, and
   X1/X2 layout.
4. Run `DATE /T`, power-cycle the main +5V rail, and run it again to verify
   oscillator operation and battery retention.

For non-invasive oscillator measurement, fit a pull-up on the open-drain MFP
pin and run `DATE /SQW`. This selects 32.768 kHz by default. `DATE /SQW 1`,
`4096`, and `8192` select the other supported frequencies; `DATE /SQW OFF`
disables the square wave. Probe MFP rather than X1/X2 with a normal oscilloscope
probe. No MFP waveform is possible until the oscillator is running.

`DATE /STATUS` reads back the key hardware registers. After selecting the
default square wave and attempting to set a date, the expected flags are
`ST=1`, `VBATEN=1`, `SQWEN=1`, and `SQWFS=3`. `OSCRUN=0` with those other flags
set confirms working I2C register access but a stopped crystal oscillator.

The 32.768kHz oscillator is a high-impedance circuit. Keep the crystal and any
specified load components off long breadboard jumpers, keep them close to X1/X2,
and remove flux or contamination that could add leakage. The load equation is
`CL = (CX1 * CX2) / (CX1 + CX2) + Cstray`, where the effective CX values also
include oscillator-pin capacitance. The 10pF/8.2pF values are therefore a
datasheet-derived design starting point, not a substitute for final frequency measurement and
calibration on the finished board.

## Filesystem Timestamp Integration

The completed FAT write path reads MCP7940N registers `00-06` through compact
6502 and Z80 backends. Shared C validates `ST`, `OSCRUN`, `VBATEN`, BCD ranges,
calendar limits, and either 12- or 24-hour mode before packing FAT date/time.
New entries receive creation, last-access, and write fields; file replacement
and append refresh the write fields. The value is cached for the duration of a
transient command so creating a directory and its `.`/`..` entries does not
perform three bus reads.

An absent, unset, stopped, invalid, or unreadable RTC produces
`1980-01-01 00:00`. The file operation continues normally. The register readers
preserve the other 8255 Port B output bits and only own the buffered SCL/SDA
drive bits.

## Alternatives Considered

### MCP7940M

The MCP7940M is not suitable for the normal battery-backed role. It can be used
only in a system whose VCC remains powered whenever time retention is required.
Adding external battery switchover to it provides no advantage over using the
MCP7940N.

### DS1337+

The DS1337+ is the preferred fallback if the MCP7940N becomes unavailable. It
is a wide-voltage I2C RTC with two alarms, battery backup, and an oscillator-stop
flag, and it is available in an 8-pin DIP. It lacks user SRAM, digital trimming,
and power-fail timestamps. It can use the same buffered I2C electrical interface
but requires its own register-level driver.

### DS1307+

The DS1307+ is usable in this 5V system and provides 56 bytes of battery-backed
RAM, but it has no alarms or digital calibration and is less capable than the
MCP7940N. Use it only when availability or existing inventory outweighs those
limitations.

### DS1302N+

The DS1302N+ uses CE, clock, and one bidirectional data pin. Its data direction
is awkward on an 8255 because direction is controlled in groups rather than per
bit. Safely separating its input and output paths would still require buffering,
while yielding no alarms and only 31 bytes of RAM. It is therefore not simpler
than the buffered I2C design.

### DS3231

A genuine DS3231 remains the better clock when intrinsic accuracy is the main
requirement because it integrates a crystal and temperature-compensated
oscillator. It can use the same buffered I2C bus, but it is not the first choice
when a through-hole, external-crystal RTC and the MCP7940N feature set are
preferred.

## References

- [MCP7940N data sheet](https://ww1.microchip.com/downloads/en/DeviceDoc/MCP7940N-Battery-Backed-I2C-RTCC-with-SRAM-20005010G.pdf): pinout, battery switchover, register map, crystal loading, and I2C requirements.
- [MCP7940M data sheet](https://ww1.microchip.com/downloads/en/DeviceDoc/20002292B.pdf): non-battery-backed variant and NC pin 3.
- [DS1337 data sheet](https://www.analog.com/DS1337/datasheet): fallback I2C RTC features and packages.
- [DS1307 data sheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS1307.pdf): 5V I2C RTC and battery-backed RAM.
- [DS1302 product information](https://www.analog.com/en/products/ds1302.html): 3-wire interface and battery-backed RAM.
- [DS3231 product information](https://www.analog.com/en/products/ds3231.html): integrated TCXO/crystal and accuracy specification.
