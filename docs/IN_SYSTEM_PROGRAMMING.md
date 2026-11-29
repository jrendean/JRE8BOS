# In-system programming feasibility

Desk assessment, 2026-11-29. No wiring or firmware has been changed and no
programming experiment has been performed. The user confirms an existing CPLD
JTAG header and chooses that update path; on-board GAL programming is deferred.
ATtiny implementation is also deferred: document requirements and revisit later.
Both current CPU builds use the
8255 adapter interface in src/drivers/driver_input_adapter.c; older VIA host
suggestions in completed plans do not describe the active driver.

| Target | Program without removing chip? | Application on that same CPU? | Decision |
| --- | --- | --- | --- |
| ATtiny861A | Yes, SPI ISP | Feasible after reset control and signal routing changes | Documented future option; no implementation now |
| ATF1504AS PLCC44 MMU | Yes, existing JTAG header | Not with the present memory/decode dependency | Existing external programming path is sufficient; no further work planned |
| CPU decoder GAL, 22V10 design | Not a practical addition to these boards | Not with the present decode dependency | Retain socket programmer; no on-board implementation planned |

## ATtiny: feasible, but current pins do not match ISP directions

The AVR supports programming with reset asserted and dedicated MOSI/MISO/SCK
roles. Its hardware programming interface does not depend on working adapter
firmware. The exact pin map and programming sequence are in section 18.6 of
the [ATtiny261A/461A/861A datasheet](https://ww1.microchip.com/downloads/en/DeviceDoc/doc8197.pdf).

| Signal | Current host connection | ISP role |
| --- | --- | --- |
| ATtiny PB0, pin 1 | 8255 PB4 output, latch | MOSI input: compatible |
| ATtiny PB1, pin 2 | 8255 PB5 output, clock | MISO output: conflicts with host output |
| ATtiny PB2, pin 3 | 8255 PC0 input, data | SCK input: host cannot drive this input line |
| ATtiny PB7, pin 10 | Reset pull-up | Needs independent host reset control |

Simply attaching ISP signals to the existing wires is insufficient. Two options:

1. Keep the accepted firmware/pin map. Add a NORMAL/PROGRAM DPDT crossover
   switch (or equivalent multiplexing): normal routes PB5 to ATtiny PB1 and
   PC0 to ATtiny PB2; program routes PB5 to ATtiny PB2 and PC0 to ATtiny PB1.
   PB4 stays connected to ATtiny PB0. Switch only with the ATtiny held in reset
   and host input polling stopped.
2. For a future board revision, permanently swap the ATtiny clock/data pin
   assignments: clock on PB2, data on PB1. Update its firmware direction and
   pin-change handling together with the wiring. This aligns the normal host
   interface with ISP and avoids the crossover switch. This is a proposed
   coordinated hardware/firmware change, not the current main HEX pinout.

Both options need independent reset assertion, a reset pull-up, common ground,
target power and a recovery ISP header. A spare host output driving an NPN
reset sink with appropriate base bias is one candidate; 8255 PB2 is unused by
the current RTC mapping, but actual board wiring must be checked. Arrange the
driver so host reset/power-up releases the ATtiny. Keep AVR reset separate
from CPU reset. Existing decoupling remains necessary. An external programmer
must have exclusive ownership of shared lines; follow the manufacturer's
[shared SPI guidance](https://onlinedocs.microchip.com/oxy/GUID-F626284A-58F0-4C25-A6F3-0EA5054F3E2B-en-US-6/GUID-487B3F5E-C5E0-4DB1-9E75-CBE2E524AD06.html).

The CPU retains RAM, SD and serial while the adapter is reset; keyboard, mouse
and SNES through it are unavailable. A portable ISP command engine can use
small 6502/Z80 PPI backends. Preserve the shared Port B bits and avoid normal
adapter polling, LCD reinitialization and competing GPIO access during ISP.
Do not change the whole 8255 Port B direction to work around the conflict.

First milestone: enter ISP, check signature 1E 93 0D, read fuses/locks and flash,
then release reset and verify normal input returns. Start with slow programming
clocks appropriate to the clock while reset is asserted. Only afterward add
prevalidated HEX loading, erase/page programming, bounded busy polling and full
readback comparison. Keep fuse writes outside the initial command. Account for
EEPROM erasure/preservation and retain external recovery access after failure.

## CPLD: in-place JTAG works; CPU self-programming does not follow

JRE8MMU.PLD identifies ATF1504AS PLCC44. Its fitter has JTAG ON; TDI/TMS/TCK/TDO
are PLCC pins 7/13/32/38 (prototype DIP adapter pins 6/11/29/34). The repo already
contains an ATMISP SVF and a successful programming/verification log. This is
stronger evidence than an assumption that the CPLD cannot be programmed in place.

The [ATF1504AS datasheet](https://ww1.microchip.com/downloads/en/DeviceDoc/ATF1504AS%28L%29-5V-64-Macrocell-CPLD-Data-Sheet-20006580A.pdf)
specifies JTAG ISP and programming protection/keeper behavior. Those features
do not guarantee continued execution of this board's changing memory logic.
Here the CPLD drives both RAM/ROM enables and SRAM upper address bits: even
code copied into RAM still depends on it. GPIO driving JTAG also requires CPU
instruction fetches through that memory path. A software-only updater cannot
rely on that path surviving erase/reconfiguration.

The user confirms the board already has a JTAG header. Retain that external
programming path and its board-specific stop/reset procedure. No CPU-driven
JTAG application, helper, new header or execution bypass is planned.

## GAL: defer

Both CPU PLDs select p22v10; the user identifies the installed parts as GAL.
The complete manufacturer/part suffix remains unconfirmed. Do not substitute
an ATF22V10 programming algorithm or voltage merely because its logic is compatible.
The [Lattice GAL22V10 datasheet](https://www.latticesemi.com/-/media/LatticeSemi/Documents/DataSheets/GAL/GAL22V10DataSheet.ashx?document_id=120)
describes programming with a supported logic programmer, not a JTAG ISP port.
The manufacturer's download link was not retrievable during this review;
exact device programming requirements need confirmation before fixture design.

These decoders generate bus selects and, on 6502, read/write strobes. Updating
them removes another prerequisite of continued CPU execution. An installed-chip
fixture would additionally need isolation from bus drivers and the appropriate
device-specific programming electrical interface. Retain the existing socket
programmer. A no-removal fixture is possible engineering work, not a useful
software-only quick win for these boards.

## Deferred ATtiny implementation checklist

- [ ] Choose crossover switching or the coordinated permanent pin reassignment.
- [ ] Check actual wiring/free reset-control GPIO on both boards; specify reset
  driver components, default levels, power ownership and recovery connector.
- [ ] Define exclusive GPIO ownership and serial-only user interaction during ISP.
- [ ] Implement portable read-only ISP/signature/fuse/flash diagnostics with
  bounded retries and small per-CPU GPIO backends; prove normal input recovers.
- [ ] Validate the complete HEX image before erase; define EEPROM preservation,
  image/device checks, page programming, verification and interrupted-update recovery.
- [ ] Measure app/code/stack/bank use and hardware-test both systems before
  enabling writes. Keep fuse changes separate and retain external recovery.

This records what a future ATtiny programmer needs. It does not authorize or
start a pin-map change, programming application, erase or fuse update.
