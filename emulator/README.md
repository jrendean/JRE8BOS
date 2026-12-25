# JRE8BOS host emulator

Accepted as good enough for current 6502/Z80 development and existing VGA
workloads by user direction, 2026-12-23. Emulator work is done for now, with
the Z80 VERA read limitation and other accuracy limits explicitly retained.
[Acceptance and evidence](docs/WORK_STATUS.md) record the scope; the
[historical checkpoint](docs/PAUSED.md) retains the earlier pause inventory.
New hardware/system/platform features must include emulator support or a linked
follow-up; concrete regressions remain maintenance work.

`./emulator/package.ps1` builds and verifies a Windows x64 ZIP with the static
MSVC runtime, launcher and retained notices. ROMs and SD images are supplied
separately. [Delivery and CI](docs/DELIVERY.md) describes package contents,
extracted-runtime checks and the Linux GCC/Clang and Windows CI gates.

SD staging automatically refreshes the managed `output/emulator/images/<cpu>/sdcard.img`
for each CPU. `run.ps1` also checks both staged folders before launching, covering
manual file changes. `scripts/build/update_emulator_sd.ps1 -Machine 6502|z80|all` can
refresh them directly. Content hashes detect edits, additions and removals;
unchanged images are skipped. Generation/replacement failures preserve the old
image. Close any session holding an image open before refreshing it, then launch
a new session to use the new files. Custom image paths remain separately managed.

This is a C11 development emulator with headless SD-to-shell boot on both boards. It lives beside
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
The pacing button is labeled **Real time / Turbo (muted)**. At 10 MHz, Real
time targets ten million CPU clocks per real second; Turbo keeps the same
virtual CPU/device clock relationships but runs as fast as the PC permits.
Slow hosts can fall behind the real-time target. Turbo playback remains muted.

**CPU** selects W65C02S or Z80 and starts a fresh emulated system with that
CPU's saved settings. RAM/devices restart; unsaved disk changes prompt for
save/discard first. A ROM/image load failure keeps the current session.
The **Serial** checkbox shows/hides the optional terminal; it is hidden by
default. Closing the serial window hides it while the UART continues running.

**Settings...** selects the ROM, SD image, STAGE0 file, SYSTEM file and staged SD
folder (apps/assets). Stage binaries remain files on the emulated SD card.
Use **Build new SD image...** after changing STAGE0/SYSTEM or the staged folder,
then **Apply and restart**. The builder accepts arbitrary host filenames and
stores them as `STAGE0.BIN`/`SYSTEM.BIN`; existing images and source files are
preserved. Selecting another existing SD image uses its existing contents.

Frequency, serial visibility, ROM/SD/stage paths, turbo, mute, keyboard SNES
port and information visibility are saved **per CPU** in
`emulator/settings.local.ini` (ignored by Git).
The last selected CPU is restored when no `-Machine` override is supplied.
`-Rom`, `-SdImage`, `-CpuHz` and `-Turbo` override the selected profile and are
saved for it. `-Settings FILE` uses an alternate settings file. Relative paths
entered in Settings resolve against the repository root.

Two windows open by default, with an optional third:

The VERA window requests a **2x framebuffer view (1280x960 client pixels)**.
The panel sits immediately to its right; optional serial spans below the pair
at half its previous height (300 pixels including its frame). The initial
layout fits down to the monitor work area when necessary, especially with
serial visible. Resizing/moving VERA repositions the other two windows beside
and below it when the drag ends. The picture keeps its 4:3 aspect ratio.

- **VERA:** the guest's VRAM and registers generate the picture. Click this
  window for US PS/2-style keyboard translation and relative mouse input through
  the modeled ATtiny host packets. Focus loss releases held input. This is not
  yet an electrical PS/2 or AVR firmware simulation.
- **Serial (optional):** type directly into the UART; Ctrl+V pastes ASCII clipboard text.
  The terminal supports an 80x30 screen, 512 retained lines, cursor/erase/edit
  controls, margins and 16-color text attributes. Wheel or Shift+Page Up/Down
  scrolls history; Shift+Home/End selects oldest/live output. See
  [the terminal contract](docs/TERMINAL.md) for supported controls and limits.
  Its shorter view follows the cursor so the latest output and prompt stay visible.
  No local echo is added. Paste/input beyond the 4096-byte host queue is rejected
  with a beep; a fast paste can still overrun the modeled 16-byte hardware FIFO.
- **System panel:** live UART MCR LEDs, HD44780-style 20x4 LCD with a green
  backlight, bezel and individual 5x8 dots, CGRAM glyphs, underline cursor and
  virtual-time blinking; CPU/bank/SD state, pause/resume, reset, speed and mute.
  The installed LCM2004E is 20x4; its CGROM variant remains unidentified.
  Reset restarts the board models while preserving RAM/RTC and the SD
  overlay; physical reset domains remain provisional. Closing VERA or the panel
  ends the session after offering to save unsaved SD changes.

**Hide information / Show information** collapses just the live information
area, leaving all controls available. The preference is per CPU. Expanded
information can scroll when the monitor cannot fit its full height. Native
labels, checkboxes, buttons and live information share the system control
background. The LCD keeps its own backlit surface; serial/video retain theirs.

Four XInput controllers map to SNES ports 1-4 while VERA has focus. XInput A/B/X/Y
map by physical position to SNES B/A/Y/X; shoulders map L/R, Back maps Select,
Start maps Start, and D-pad/left stick map directions. Disconnect sends a release
on the next poll. The panel can assign keyboard controller mode to any one of
the four ports: arrows, Z=B, X=A, A=Y, S=X, Q=L, W=R, Enter=Start,
right Shift=Select. These keys are consumed by controller mode; choose
**Keyboard: PS/2** for normal typing. **Input > Controller keys and buttons**
edits per-CPU keyboard and XInput bindings; see [the binding contract](docs/INPUT_BINDINGS.md).
General HID/DirectInput remains open. Mouse wheel packets are supported; extra buttons and pointer
locking remain unimplemented.

PSG/PCM audio goes to the Windows default playback device. Turbo is muted;
pause/mute/host underruns never alter guest audio state. Switch to **Real time**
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
Live panel updates are buffered and limited to five per second, leave the
settings controls alone, and skip unchanged paused states. The separate file
settings dialog is not periodically invalidated. VERA frames and serial output
also use buffered paints; hidden/minimized views do not generate timer paints.
They also exercise CPU changes, failed-load rollback, per-CPU clocks/serial,
live speed changes and window hiding, using isolated test settings. Run
`emulator/tests/test_sd_image.ps1` for stage-file override/image-preservation
checks; native `-Test` and CTest include settings persistence/default tests.

## VERA timing and app acceptance

VERA runs a headless 25 MHz VGA timeline (800 clocks x 525 lines), with sticky
VSYNC/LINE/sprite-collision flags, write-one-to-clear acknowledgement and live
audio-FIFO-low status. The current physical systems have **no interrupts wired**;
the default profiles leave UART and VERA CPU IRQ inputs disconnected. Apps poll
the flags normally. CPU interrupt-delivery fixtures explicitly connect a test
wire and do not alter the profiles.

The CLI and desktop default to the R48.156.1 compatibility profiles established
from the installed module's register capture and independently checked R48
candidate RTL: `r48.156.1` on 6502 and `r48.156.1-z80` on Z80. The latter retains
the installed Z80 board's measured lack of FX read events. Select
`--vera-profile r48.156.1` for the independent R48 reference on either CPU,
or `--vera-profile rev4` for the older contract;
the desktop Settings dialog offers both profiles separately for each CPU.
The rev4 profile ignores reserved CTRL bits and reports newer version probes
unavailable. [R48 coverage and remaining boundaries](docs/R48_PROFILE.md). Sprite
priority follows that RTL: higher Z wins, then lower index at equal Z. The
4 KiB audio FIFO has 4095 usable bytes because its ring reserves one slot.
Composite/interlaced mode writes stop as unimplemented; FPGA fetch arbitration,
sprite render-time limits, sub-line effects and installed-module parity remain open.

The RTC defaults to absent on 6502 and present on Z80, matching the user's
boards. Override with `--rtc present|absent` or the desktop's **RTC connected**
setting. The existing powered-off RTC endpoint releases I2C without responding;
its saved power state retains the selection across snapshots and reset.

After building, run unchanged guest VERA diagnostics and the existing game:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File emulator/tests/smoke_vera.ps1
```

Both boards run at 10 MHz through ROM/STAGE0/SYSTEM and FAT/SPI. The suite tests
VERA status/version probing, 120-frame PSG pulse/noise tests and left/right
routing, bitmap bars/checker, tile scrolling, sprites, viewport controls and
`GAMES\GAME /verify`. It checks game assets in VRAM, adapter keyboard/SNES
movement and exit, and restoration to text. Commands use paced UART typing;
the real modeled FIFO is not bypassed. Artifacts under `output/emulator/vera-apps/`
include serial logs, BMP frames, 48 kHz stereo WAV recordings and guest hashes.
Base SD images remain read-only. Audible/physical output confirmation remains
separate from these software checks.

## Build and check

On Windows, from a normal PowerShell session at the repository root:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File emulator/build.ps1 -Test
.\output\emulator\msvc\jre8emu.exe --machine 6502
```

The script discovers Visual Studio with `vswhere`, initializes its x64 developer
environment and builds the CMake project using MSVC. Install **Desktop development with C++**,
including MSVC x64/x86 tools, a Windows SDK, and **C++ CMake tools for Windows**.
The script uses NMake and Release mode; source lists and tests live only in
`CMakeLists.txt`. The top-level aliases are `make emulator` and `make test_emulator`.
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

For Linux/macOS/WSL with CMake and a C11 compiler, build with
`sh emulator/build.sh`, or build and test with `sh emulator/build.sh --test`.
Products go to `output/emulator/posix/`. These wrappers use the same CMake
definition as Windows and VS Code; there is no separate fallback source list.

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
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/build/create_sd_image.ps1 -Source output/sd/6502 -Destination output/emulator/images/6502/sdcard.img
.\output\emulator\msvc\jre8emu.exe --machine 6502 --rom output\rom\6502\rom_burn.bin --cpu-hz 1000000 --cycles 50000000 --sd-image output\emulator\images\6502\sdcard.img
```

For Z80, build its image and use its own ROM and clock setting:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/build/create_sd_image.ps1 -Source output/sd/z80 -Destination output/emulator/images/z80/sdcard.img
.\output\emulator\msvc\jre8emu.exe --machine z80 --rom output\rom\z80\rom_burn.bin --cpu-hz 4000000 --cycles 100000000 --sd-image output\emulator\images\z80\sdcard.img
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
guest writes go to an in-memory overlay. Save it explicitly using the sidecar
options below; otherwise it is discarded on exit. Images are limited to 32 MiB.

`--cpu-hz` and `--uart-hz` are simulation settings, not confirmed installed
clocks. UART defaults to a 1,843,200 Hz reference; divisor 3 gives 38,400 baud.
UART IRQ is disconnected on the default polling profile. Outgoing bytes appear
on stdout after character deadlines; `--serial-out FILE` captures only guest
bytes to a new file. The frontend currently runs bounded batches, not an
interactive desktop terminal. For scripted serial input:

```powershell
[IO.File]::WriteAllBytes((Join-Path $PWD 'output\emulator\msvc\commands.bin'),[Text.Encoding]::ASCII.GetBytes("DIR`r"))
.\output\emulator\msvc\jre8emu.exe --machine 6502 --rom output\rom\6502\rom_burn.bin --cpu-hz 1000000 --cycles 80000000 --sd-image output\emulator\images\6502\sdcard.img --serial-in output\emulator\msvc\commands.bin --serial-start-ms 40000
```

Input goes through UART framing deadlines. Start time defaults to 1,000 virtual
ms; choose a later time for commands after boot. Input files are limited to
4,096 bytes; the actual receiver FIFO remains 16 bytes, so input faster than
the guest consumes can cause a modeled overrun. The RTC starts at deterministic
**2000-01-01 00:00:00**, advances in virtual time, and survives CPU reset in
memory. Register masks, coherent reads, alarms/MFP, trimming and explicit
battery/power transitions have functional fixtures. Snapshots persist this
state; there is no separate RTC file or host wall-clock synchronization.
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
[VERA_SPI_REVIEW.md](../docs/hardware/VERA_SPI_REVIEW.md); guest code is unchanged.

## Save SD changes, snapshots and input recordings

Headless runs accept `--sd-overlay-in FILE` and `--sd-overlay-out FILE`.
Use the same sidecar for both to continue and save a session. The base SD image
remains read-only; sidecars check its SHA-256 identity. Failed loads retain
existing writes, and saves publish through a temporary file and atomic replace.
`--sd-mode sdsc` selects byte-addressed SDv2 SDSC; the default is synthetic SDHC.
Small development images do not represent a commercially conforming SDHC capacity.

`--snapshot-out FILE` saves the CPU, RAM, virtual clocks, devices, pending
transactions, host input and SD overlay. Resume using `--snapshot-in FILE`
with the same `--machine`, ROM and base image. Supply `--cpu-hz` as usual;
the snapshot restores its saved frequency and `--cycles` runs additional cycles.
Snapshots use format 10 with explicit little-endian fields and a checksum,
including the VERA profile, active FX, clocked audio/video/bus pipelines,
dedicated display memories, CSD and optional AVR/wire state. Formats 1-9
remain loadable; previously absent internal state is initialized deterministically.
Those older formats select rev4 automatically; format 10 restores its saved
profile regardless of the startup setting. Run manifests include `vera_profile`.
Firmware snapshots require the same external flash image. The stored state is
not a native struct dump. It supports the built-in CPU scheduler and excludes
custom scheduled events and interrupt-acknowledge callbacks. Host terminal
contents, settings and queued speaker samples are outside the snapshot.

The desktop **State** menu offers save/load snapshots, instruction stepping
and input recording; **Storage** offers SD save/load/discard, and **Audio**
offers reconnect. Loading a snapshot pauses the system.
Leaving a session with unsaved SD changes prompts to save or discard them.
**Record inputs** writes a companion `<recording>.state`; stop recording
to save the `.replay` file. Replay it headlessly with the companion snapshot,
`--replay FILE` and an additional cycle budget. Recording captures serial,
keyboard, mouse, wheel, controller, release and adapter-drain events at virtual
ticks. Changes to CPU/clock/reset/storage are blocked while recording. Initial
state hashes must match; only recorded events drive headless replay.

`--debug-script FILE` accepts `regs`, `peek memory|io ADDRESS COUNT`,
`break ADDRESS`, `watch memory|io read|write FIRST LAST`, `run CYCLES`,
`step INSTRUCTIONS` and `clear`. Numbers are decimal or `0x` hexadecimal;
`#` starts a comment. Peeks use the side-effect-free device inspection path.
Run `emulator/tests/smoke_state.ps1 -Executable <headless-exe>` for bounded
both-CPU CLI acceptance. Native CTest covers mid-instruction continuation,
device half-transactions, replay and rejected loads.

`--digest-out FILE` creates a new `J8RUN1` text manifest and refuses to overwrite
an existing file. It records ROM/base-image identities, final snapshot and
640x480 RGB8 frame digests, and the little-endian signed stereo16 sample digest
and frame count for the additional run window. Audio uses the modeled VERA
sample stream before host playback resampling; the frame is the final image,
not a recording of every displayed frame. Restored CPU frequency and cumulative
cycles/time are reported. Source revision/dirty status are captured at CMake
configuration time; use the same clean revision and rebuild for reproducibility.
Checksums detect differences; they do not authenticate files. Faulted snapshots
can be loaded for inspection, remain paused/faulted, and cannot resume execution.

`--digest-out FILE` creates a new `J8RUN1` text manifest and refuses to overwrite
an existing file. It records ROM/base-image identities, final snapshot and
640x480 RGB8 frame digests, and the little-endian signed stereo16 sample digest
and frame count for the additional run window. Audio uses the modeled VERA
sample stream before host playback resampling; the frame is the final image,
not a recording of every displayed frame. Restored CPU frequency and cumulative
cycles/time are reported. Source revision/dirty status are captured at CMake
configuration time; use the same clean revision and rebuild for reproducibility.
Checksums detect differences; they do not authenticate files. Faulted snapshots
can be loaded for inspection, remain paused/faulted, and cannot resume execution.

Optional input firmware: select a raw ATtiny861A `.bin` in desktop Settings,
or pass `--adapter-firmware FILE` to the CLI. The firmware runs at nominal
8 MHz with digital PS/2/SNES devices; leaving the path blank selects packet
input. Firmware snapshots require the same firmware image when loading. See
[firmware backend and validation](docs/ADAPTER_FIRMWARE.md#runtime-firmware-backend).
