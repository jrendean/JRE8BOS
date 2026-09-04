# Real-Time Clock Plan

## Decision

Use an existing DS1306 as the first JRE8BOS real-time clock. It provides BCD
time/date, alarms, 96 bytes of battery-backed RAM, a 1Hz output, and a serial
interface that supports SPI modes 1 and 3 or 3-wire operation. The DS1306 is a
good fit for the current 5V systems and for the planned 16550/8255-oriented
I/O direction on 6502, Z80, and a future 8088/8086 board.

Use the DS1306 in four-wire SPI mode, mode 3 in software, rather than tying
SDI and SDO together for 3-wire mode. Four-wire mode uses a dedicated input and
output signal, which works cleanly with a PPI whose output and input bits may
belong to different ports. It also avoids accidental bus contention during a
read. This is a board-level serial peripheral, not a memory-mapped RTC register
device, so the CPU-specific decoder only needs to provide ordinary GPIO access.

The DS1990A is a serial-number iButton, not an RTC. It contains a
factory-programmed unique 64-bit 1-Wire identifier and is suitable only for a
future removable user/profile/token or asset-identification experiment.

The NEC uPD1990AC is different: it is a genuine serial calendar/clock IC. It is
historically practical with an 8255, but it has a custom interface with command
bits, strobe, shift clock, serial data input/output, and control pins. Its
40-bit BCD time register holds month, weekday, date, hour, minute, and second;
there is no year field. It is a fine period-correct option, but the DS1306 needs
fewer GPIO signals, has a conventional SPI protocol, includes year/leap-year
calendar handling, supports battery backup, and has 96 bytes of NVRAM. Use the
uPD1990AC only if preserving a specific vintage hardware style is more valuable
than a small, portable driver.

## Recommended DS1306 Wiring

Assumes the 16-pin DIP DS1306 and a 5V host logic domain.

```text
CPU/PPI or GPIO                 DS1306 DIP pin
----------------------------    ------------------------------
RTC_CE (high-active) --------- 10 CE
RTC_SCLK --------------------- 11 SCLK
RTC_MOSI --------------------- 12 SDI
RTC_MISO <-------------------- 13 SDO

+5V -------------------------- 16 VCC1
+5V -------------------------- 14 VCCIF    (sets SDO logic-high level)
GND --------------------------  8 GND
+5V --------------------------  9 SERMODE  (select SPI mode; tie to GND only for 3-wire mode)

32.768kHz, 6pF-load crystal --  3 X1 and 4 X2, placed close to the IC
CR2032 positive -------------  2 VBAT
CR2032 negative ------------- GND
GND --------------------------  1 VCC2     (unused rechargeable-backup input)

Optional RTC_1HZ <------------  7 1Hz      (open drain; fit a pull-up)
Optional RTC_INT0_N <---------  5 INT0     (open drain; fit a pull-up)
Leave unconnected ------------  6 INT1, 15 32kHz
```

Fit a 0.1uF ceramic decoupling capacitor directly between VCC1 and GND. Do not
enable the DS1306 trickle charger when using a CR2032 or another nonrechargeable
lithium cell. The exact crystal layout and loading must follow the DS1306 data
sheet; use a 32.768kHz crystal specified for 6pF load capacitance and keep X1/X2
short and away from the serial lines.

`RTC_CE` is high-active, matching the DS1306 `CE` pin. The driver drives it low
while idle and high for an active transaction. Do not share it with SD or VERA.

## Board and Platform Integration

Reserve these named signals on future CPU/I/O boards:

```text
RTC_CE, RTC_SCLK, RTC_MOSI, RTC_MISO
optional: RTC_1HZ, RTC_INT0_N
```

On a 8255-based board, place CE/SCLK/MOSI on output-capable PPI bits and MISO on
an input-capable bit. The RTC does not need an address-decoder slot, interrupt,
or wait state for initial polling support. On an 8088/8086 CPU card, use the
same four logical GPIO signals through its PPI/GPIO card; do not create a
CPU-specific RTC ABI or hardwire a port number into shared code.

SPI is preferred over I2C for the first board. A normal 8255 has push-pull GPIO,
so SPI can be bit-banged directly with three outputs and one input. I2C needs
open-drain SDA/SCL with pull-ups; a bare 8255 cannot safely release an individual
output line high without an external open-drain buffer or a carefully designed
bidirectional circuit. An I2C RTC such as DS3231 is still a good option for a
future dedicated I2C controller or open-drain GPIO board, but it should not add
that hardware solely to replace the DS1306 already available.

The initial driver should be a portable C interface with small platform GPIO
callbacks. It should:

1. initialize the oscillator and clear any write-protect state;
2. read/write the DS1306 clock burst registers in BCD;
3. validate BCD/date ranges and expose a neutral date-time structure;
4. leave alarms, 1Hz interrupts, and the 96-byte RTC RAM for later work.

The OS should continue to boot without an RTC. A future `DATE`/`TIME` command
can set and display time, and file-creation/write helpers can replace their
current fixed placeholder timestamps only after a valid RTC time is available.
For the first implementation, poll time on demand; the 1Hz output is not needed.

## Better New-Part Alternative

For a newly purchased clock, prefer a genuine DS3231 over another DS1306 when
long-term accuracy matters. The DS3231 includes its crystal and TCXO, uses I2C,
and is specified at +/-2ppm from 0C to 40C. It would need two open-drain GPIO
signals with pull-ups instead of the DS1306's four SPI signals. It is a better
clock, but not enough of a benefit to discard the DS1306 parts already on hand.

## References

- [DS1306 data sheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS1306.pdf): pin functions, 6pF crystal requirement, power inputs, and SPI/3-wire modes.
- [DS1990A data sheet](https://www.analog.com/media/en/technical-documentation/data-sheets/ds1990a.pdf): unique-ID 1-Wire iButton, not an RTC.
- [uPD1990AC data sheet](https://www.alldatasheet.com/datasheet-pdf/pdf/113488/NEC/UPD1990AC.html): serial I/O calendar/clock interface and device description.
- [DS3231 product data](https://www.analog.com/en/products/ds3231.html): integrated TCXO/crystal and accuracy specification.
