# Real-Time Clock Plan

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

Assumes the 8-pin PDIP MCP7940N, a 5V host logic domain, and one 74LS07 powered
from the same 5V supply.

```text
8255 and buffer                     MCP7940N PDIP pin
---------------------------------   ------------------------------
PB0 -> 74LS07 open collector ----- 6 SCL
PC3 <----------------------------- 6 SCL bus-level sense
PB1 -> 74LS07 open collector ----- 5 SDA
PC2 <----------------------------- 5 SDA bus-level sense

+5V ------------------------------ 8 VCC
GND ------------------------------ 4 VSS
CR2032 positive ------------------ 3 VBAT
CR2032 negative ------------------ GND

32.768kHz crystal ---------------- 1 X1 and 2 X2
Optional RTC_MFP <---------------- 7 MFP (open drain; fit a pull-up)
```

Fit these supporting components:

- 4.7k pull-ups from SCL and SDA to the main +5V rail. These are suitable for
  the short, low-speed board bus; verify rise time if the bus is extended.
- 10k pull-ups from the two 8255 output pins to +5V, on the input side of the
  74LS07. They keep both buffer outputs released while the 8255 is reset and its
  ports are inputs.
- A 0.1uF ceramic decoupling capacitor at both the MCP7940N and 74LS07 supply
  pins.
- A 32.768kHz tuning-fork crystal specified for 6pF to 9pF load capacitance and
  the external load capacitors calculated for that crystal and board stray
  capacitance. Place the crystal and capacitors close to X1/X2 and away from
  the I2C lines.
- A pull-up on MFP only if its alarm, square-wave, or GPIO function is used.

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

Implement a small bit-banged I2C layer first. Its platform callbacks should be
expressed as drive-low, release, and read operations rather than ordinary
push-pull zero/one writes. Begin at approximately 100kHz or slower; RTC access
does not benefit from operating near the MCP7940N 400kHz limit.

The I2C layer should provide:

1. START, repeated-START, STOP, byte write, byte read, ACK, and NACK;
2. timeouts while waiting for a released bus line to become high;
3. bus recovery by releasing SDA and pulsing SCL up to nine times before STOP;
4. a neutral interface that is not tied to the MCP7940N register map.

The MCP7940N driver should then:

1. probe the 7-bit I2C address `0x6F` without making RTC absence fatal;
2. start the oscillator with the seconds-register `ST` bit;
3. enable battery backup with `VBATEN` when a battery is fitted;
4. inspect oscillator and power-fail status before accepting the stored time;
5. read the power-down and power-up timestamps before clearing `PWRFAIL`;
6. read and write the BCD calendar registers and validate all field ranges;
7. expose a CPU-independent date-time structure to the OS;
8. leave alarms, MFP output, calibration, and the 64-byte SRAM for later work.

The OS must continue to boot without an RTC or with an invalid RTC value. A
future `DATE`/`TIME` command can set and display time, and file-creation/write
helpers can replace their fixed placeholder timestamps only after a valid RTC
time is available. Poll the clock on demand initially; MFP is not required for
the first implementation.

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
