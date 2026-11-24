# JRE8BOS host emulator

This is a C11 emulator under development with headless SD-to-shell boot on both boards. It lives beside
`src/`; guest OS, drivers, and firmware stay in their existing paths. Host
builds do not need cc65, z88dk, SDL, network downloads, or guest source linkage.

Implemented: pinned cycle-stepped W65C02S and Z80 cores, rational-clock event scheduler,
bounded headless execution with CSV bus traces, strict 32 KiB ROM loading,
65C02/Z80 decoder profiles, 512 KiB SRAM, revision-10 MMU/banking, and memory
inspection without side effects. Both CPUs boot unmodified ROM/stage/system
from a generated FAT image to the shell, with serial input/output. Models include
UART, VERA register/VRAM/SPI, SD, mode-0 8255s, basic LCD, RTC/I2C, and an input
adapter packet transport. A native Win32 desktop presents VERA, serial and
the system panel. Functional VERA text/tiles/bitmaps/sprites, PSG/PCM sound and
focused adapter input are implemented; device/timing gaps remain below. SRAM
initialization is zeroed. Both physical CPU boards run at 10 MHz, as confirmed
by the user; open-bus behavior and measured timing remain unverified.

## Run the Windows desktop

From the repository root in PowerShell:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File emulator/run.ps1
# Or explicitly choose a board:
powershell -NoProfile -ExecutionPolicy Bypass -File emulator/run.ps1 -Machine z80
```

The launcher builds a missing executable and creates a missing default SD image
from the existing `output/sd/<machine>` staging tree. It preserves existing
images. Use `-Build` to rebuild, `-Turbo` for faster boot, or `-Rom`, `-SdImage`
and `-CpuHz` to choose inputs. No additional Visual Studio workload is needed.
Both CPU profiles default to **10 MHz**. The panel's frequency dropdown offers
**1, 2, 4, 8, 10, 12, 16 and 20 MHz**; changing it preserves the running guest.
Turbo controls wall-clock pacing separately from the selected CPU frequency.

**CPU** selects W65C02S or Z80 and starts a fresh emulated system with that
CPU's saved settings. RAM/devices restart and the previous session's volatile
disk writes are discarded. A ROM/image load failure keeps the current session.
The **Serial** checkbox shows/hides the optional terminal; it is hidden by
default. Closing the serial window hides it while the UART continues running.

**Settings...** selects the ROM, SD image, STAGE0 file, SYSTEM file and staged SD
folder (apps/assets). Stage binaries remain files on the emulated SD card.
Use **Build new SD image...** after changing STAGE0/SYSTEM or the staged folder,
then **Apply and restart**. The builder accepts arbitrary host filenames and
stores them as `STAGE0.BIN`/`SYSTEM.BIN`; existing images and source files are
preserved. Selecting another existing SD image uses its existing contents.

Frequency, serial visibility, ROM/SD/stage paths, turbo, mute and keyboard SNES
port are saved **per CPU** in `emulator/settings.local.ini` (ignored by Git).
The last selected CPU is restored when no `-Machine` override is supplied.
`-Rom`, `-SdImage`, `-CpuHz` and `-Turbo` override the selected profile and are
saved for it. `-Settings FILE` uses an alternate settings file. Relative paths
entered in Settings resolve against the repository root.

Two windows open by default, with an optional third:

- **VERA:** the guest's VRAM and registers generate the picture. Click this
  window for US PS/2-style keyboard translation and relative mouse input through
  the modeled ATtiny host packets. Focus loss releases held input. This is not
  yet an electrical PS/2 or AVR firmware simulation.
- **Serial (optional):** type directly into the UART; Ctrl+V pastes ASCII clipboard text.
  The terminal supports a basic 80x30 screen and common ANSI cursor/clear codes.
  No local echo is added. Paste/input beyond the 4096-byte host queue is rejected
  with a beep; a fast paste can still overrun the modeled 16-byte hardware FIFO.
- **System panel:** live UART MCR LEDs, 20x4 provisional LCD view including
  CGRAM glyphs, CPU/bank/SD state, pause/resume, reset, speed and mute controls.
  Reset restarts the board models while preserving RAM/RTC and the volatile SD
  overlay; physical reset domains remain provisional. Closing VERA or the panel
  ends the session and discards volatile SD writes.

Four XInput controllers map to SNES ports 1-4 while VERA has focus. XInput A/B/X/Y
map by physical position to SNES B/A/Y/X; shoulders map L/R, Back maps Select,
Start maps Start, and D-pad/left stick map directions. Disconnect sends a release
on the next poll. The panel can assign keyboard controller mode to any one of
the four ports: arrows, Z=B, X=A, A=Y, S=X, Q=L, W=R, Enter=Start,
right Shift=Select. These keys are consumed by controller mode; choose
**Keyboard: PS/2** for normal typing. General HID/DirectInput and custom bindings
remain open. Mouse wheel/extra buttons and pointer locking are not implemented.

PSG/PCM audio goes to the Windows default playback device. Turbo is muted;
pause/mute/host underruns never alter guest audio state. Switch to **Speed: 1x**
to hear sound. The panel reports an unavailable audio device without stopping
the guest. Host output is 48 kHz stereo with simple resampling; noise phase,
FPGA pipeline latency, filtering and installed-module parity remain open.

Desktop acceptance (requires staged guest artifacts and opens test windows):

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File emulator/tests/smoke_desktop.ps1
```

This boots both boards, sends `DIR` through serial and adapter keyboard paths,
checks a nonuniform VERA frame and read-only image preservation, and saves
serial reports plus window BMP previews under `output/emulator/desktop-smoke/`.
These functional checks do not replace physical controller/speaker testing.
They also exercise CPU changes, failed-load rollback, per-CPU clocks/serial,
live speed changes and window hiding, using isolated test settings. Run
`emulator/tests/test_sd_image.ps1` for stage-file override/image-preservation
checks; native `-Test` and CTest include settings persistence/default tests.

## Build and check

On Windows, from a normal PowerShell session at the repository root:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File emulator/build.ps1 -Test
.\output\emulator\msvc\jre8emu.exe --machine 6502
```

The script discovers Visual Studio with `vswhere`, initializes its x64 developer
environment and builds using MSVC. Install **Desktop development with C++**,
including MSVC x64/x86 tools and a Windows SDK. CMake is optional for this route.
To select another installation, supply `-VisualStudioPath 'C:\path\to\VS'`.
No WSL or guest-system compilers are involved in the Windows build.

Alternatively, with CMake 3.20+ and a native C11 compiler (use an x64 Visual
Studio developer shell on Windows):

```powershell
cmake -S emulator -B output/emulator/build
cmake --build output/emulator/build --config Debug
ctest --test-dir output/emulator/build -C Debug --output-on-failure
```

Without a ROM argument, the executable reports the profile and exits. Tests
cover both maps and all banks, physical aliases, ROM reclaim, scheduler edge
ordering and overflow, rational clock drift, selected CPU bus sequences,
interrupts, WAI/STP, BCD, file validation and trace formatting. These targeted
fixtures are not full CPU conformance or physical hardware timing verification.
Additional tests exercise UART framing/FIFOs/interrupts, VERA register ports,
SD initialization/read/write/CRC/overlays, RTC I2C/calendar and adapter transport.

For Linux/WSL with a C11 compiler but no CMake, the same core and checks build
with `sh emulator/build.sh`. Products go to `output/emulator/posix/`.

## Layout and next steps

```text
include/jre8emu/         Bus, device, board, MMU, and machine interfaces
src/core/               Machine bus, scheduler, CPU runner, ROM loading and traces
src/machines/           CPU-local decoder profiles
src/cpu/                W65C02S/Z80 adapters behind a shared interface
src/devices/            MMU, UART, VERA/SPI/SD, GPIO/LCD/adapter, RTC/I2C
src/frontend/headless/  Profile reporting and bounded ROM execution
src/frontend/desktop/   Native Win32 windows, focused input, WinMM speaker output
third_party/            Pinned CPU cores and VERA reference notices/provenance
tests/                  Core/device regressions and unmodified-guest boot smoke test
docs/                   Delivery sequence and accuracy evidence
```

Follow [IMPLEMENTATION.md](docs/IMPLEMENTATION.md) for the exact next slices and
[ACCURACY.md](docs/ACCURACY.md) for current gaps. The broader contract is in
[EMULATOR_PLAN.md](../docs/EMULATOR_PLAN.md). Any new system functionality must
be accounted for in the emulator in the same change or a linked backlog item.

## Boot from an SD image on Windows

From the repository root after building:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/create_sd_image.ps1 -Source output/sd/6502 -Destination output/images/6502/sdcard.img
.\output\emulator\msvc\jre8emu.exe --machine 6502 --rom output\rom\6502\rom_burn.bin --cpu-hz 1000000 --cycles 50000000 --sd-image output\images\6502\sdcard.img
```

For Z80, build its image and use its own ROM and clock setting:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/create_sd_image.ps1 -Source output/sd/z80 -Destination output/images/z80/sdcard.img
.\output\emulator\msvc\jre8emu.exe --machine z80 --rom output\rom\z80\rom_burn.bin --cpu-hz 4000000 --cycles 100000000 --sd-image output\images\z80\sdcard.img
```

Run the image-generation command before the first boot: the emulator does not
create `sdcard.img` automatically. The `--sd-image` path must name an existing
image (for example, use `boot-a.img` if that is the image you created). Paths
are relative to the current working directory; run these examples at the
repository root. A file-open error reports the path and operating-system reason;
the sector/size limits apply to invalid image contents.

Requires existing guest ROM/staged binaries. The image generator creates a new
16 MiB FAT16 image with deterministic names/metadata and refuses to overwrite an
existing image. Reuse an image directly or choose a new destination. The guest
traverses FAT and runs both loaders normally. The base image opens read-only;
guest writes go to a volatile overlay discarded on exit. Persistent overlays
and snapshots remain open. Images are currently limited to 32 MiB.

`--cpu-hz` and `--uart-hz` are simulation settings, not confirmed installed
clocks. UART defaults to a 1,843,200 Hz reference; divisor 3 gives 38,400 baud.
UART IRQ is disconnected on the default polling profile. Outgoing bytes appear
on stdout after character deadlines; `--serial-out FILE` captures only guest
bytes to a new file. The frontend currently runs bounded batches, not an
interactive desktop terminal. For scripted serial input:

```powershell
[IO.File]::WriteAllBytes((Join-Path $PWD 'output\emulator\msvc\commands.bin'),[Text.Encoding]::ASCII.GetBytes("DIR`r"))
.\output\emulator\msvc\jre8emu.exe --machine 6502 --rom output\rom\6502\rom_burn.bin --cpu-hz 1000000 --cycles 80000000 --sd-image output\images\6502\sdcard.img --serial-in output\emulator\msvc\commands.bin --serial-start-ms 40000
```

Input goes through UART framing deadlines. Start time defaults to 1,000 virtual
ms; choose a later time for commands after boot. Input files are limited to
4,096 bytes; the actual receiver FIFO remains 16 bytes, so input faster than
the guest consumes can cause a modeled overrun. The RTC starts at deterministic
**2000-01-01 00:00:00**, advances in virtual time, and survives CPU reset in
memory. Persistence, battery domains, alarms and calibration effects remain
open; there is no host wall-clock synchronization.
For a CSV trace, append `--trace output\emulator\msvc\boot.csv`. The pathname
must be new; pick another name to retain prior captures. On Linux/WSL the same
arguments work with `output/emulator/posix/jre8emu` and forward-slash paths.
One row per scheduled CPU cycle records nanosecond tick, active/idle, SYNC,
address, direction, data and result. The appended `signals` column is a hexadecimal
bitmask: M1=01, refresh=02, interrupt acknowledge=04, HALT=08, stall=10,
reset=20. Z80 rows represent T-states; bus requests are upstream access strobes,
not a recording of physical pin levels. Refresh does not read a device and
interrupt acknowledge uses a separate runner callback. Without that callback,
acknowledge stops explicitly as unimplemented. Failed reads have no valid response byte.
WAI/STP idle rows do not perform bus accesses. Device models advance before CPU
sampling, including during WAI/STP. Trace write errors make the command fail.

Without an SD image, the ROM reports its boot read error and reaches the ROM
monitor. With the staged image for either board, it reaches `A:\>` and can run `DIR`, `DATE`
and `BANK VERIFY`. Reaching the requested cycle budget returns
0, malformed arguments return 2, and load/device/trace errors return 1. The
cycle budget includes reset, wait/stall and stopped CPU clocks.

See [CPU_SELECTION.md](docs/CPU_SELECTION.md) for core selection and limits;
[ACCURACY.md](docs/ACCURACY.md) records the specific ROM hash and evidence.
Run real-guest acceptance cases after building the emulator and guest artifacts:
`powershell -NoProfile -ExecutionPolicy Bypass -File emulator/tests/smoke_boot.ps1 -Machine all`.
This also checks deterministic images and read-only base preservation.
Use `-Machine 6502` (the default) or `-Machine z80` to test one board. The Z80
cases use 4 MHz, 160 million T-states and input at 20,000 virtual ms; the 65C02
cases use 1 MHz, 80 million cycles and input at 40,000 virtual ms.

SPI control bits follow original VERA RTL. A suspected mismatch in the current
guest driver's Slow Clock/Auto-TX constants is documented in
[VERA_SPI_REVIEW.md](../docs/VERA_SPI_REVIEW.md); guest code is unchanged.
