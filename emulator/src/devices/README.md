# Device boundaries

The machine bus now routes to MMU, UART, VERA/SPI/SD and both 8255s. GPIO connects
the LCD nibble bus, input-adapter packet transport and MCP7940N open-drain I2C.
Devices advance in virtual time before CPU sampling, including during WAI/STP;
debugger inspection does not change them. See the accuracy matrix for each
model's incomplete features and timing assumptions.

Shared models serve every board profile. Functional snapshot VERA rendering and
sample-level PSG/PCM now work headlessly and in the desktop. Next: VERA raster,
fetch and audio pipeline fidelity, RTC
alarms/calibration/power domains, full LCD behavior and AVR/PS2/SNES execution.
VERA integration must expose device-time advancement, register access, IRQ,
SPI attachment, frame output, and audio output independently of host windows.
Disk sectors sit below an SD protocol model, not a guest file/OS shortcut.
