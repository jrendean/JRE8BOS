# Getting Started and Contributing

This is the tooling guide for building JRE8BOS software, firmware,
programmable logic, and ROM images on Windows, Linux, and macOS. You only need
the tools for the component you intend to build.

From the repository root, `make test_input` checks adapter wheel/key protocols,
`make test_media` checks shared app input/timing/graphics/audio services, and
`make test_control` checks cancellation/cleanup on both compilers. `make test`
includes these with the existing BASIC, FAT, PSG and SD-tool checks. Build the
separate adapter firmware with `make attiny_input_adapter`; flashing and physical
acceptance remain manual. See [work status](docs/WORK_STATUS.md) and
[shared app services](docs/sdk/APP_MEDIA.md).

VI.COM builds with both normal platform targets. See [VI.md](docs/apps/VI.md) for
the matching VI.COM/VI.OVL/FWRITE.OVL package, keys and hardware checks.
`make test_vi` uses the existing emulator core library for both-CPU guest tests;
building/running these tests does not resume paused emulator feature work.

## Recommended tool location

Keep portable compiler ZIPs and command-line utilities under one root:

```text
C:\JRE8BOS-Tools\
  make\bin\make.exe
  cc65\bin\cl65.exe
  z88dk\bin\zcc.exe
  z88dk\lib\config\
  avr8-gnu-toolchain\bin\avr-gcc.exe
  avrdude\avrdude.exe
  openocd\bin\openocd.exe
  minipro\minipro.exe                 optional
  zadig\zadig.exe                     optional
  vscode\                             optional portable VS Code
```

On Windows, the makefile checks `JRE8BOS_TOOLROOT`, then
`C:\JRE8BOS-Tools`, then the normal `PATH`. Override the root for one build
with:

```powershell
$env:JRE8BOS_TOOLROOT = "D:\RetroTools"
make 6502
```

To add all existing folders under the tool root to the current PowerShell
session and report missing tools, dot-source the supplied script:

```powershell
. .\scripts\utils\activate_toolchain.ps1
```

Dot-sourcing is important: it allows the script's `PATH`, `ZCCCFG`, and
`JRE8BOS_TOOLROOT` changes to remain in the current terminal. VS Code terminals
opened for this repository use the same default layout through
`.vscode/settings.json`.

For an existing machine, copy or extract portable tools into this layout first,
run both platform builds, and only then remove old copies or obsolete `PATH`
entries. Current common locations such as `C:\cc65`, `C:\z88dk`, and `C:\AVR`
can coexist during migration because the unified root takes precedence.

On Linux and macOS, the equivalent optional root is:

```text
$HOME/.local/jre8bos-tools/
```

Source the POSIX activation script when using that layout:

```sh
. ./scripts/utils/activate_toolchain.sh
```

Package-manager tools do not need to be copied into this directory. The
makefile checks the unified root first and then uses commands found on `PATH`.

## Tool matrix

| Component | Required tools | Build or operation |
| --- | --- | --- |
| 65C02 ROM, stage zero, system, and apps | GNU Make, cc65 (`cl65`, `ca65`, `ld65`), Windows PowerShell | `make 6502` |
| Z80 ROM, stage zero, system, and apps | GNU Make, z88dk (`zcc` and bundled tools), Windows PowerShell | `make z80` |
| Both CPU platforms | Both toolchains above | `make` (ROMs and SD trees); `make system` (SD trees only) |
| Regression tests | GNU Make, cc65 including sim65, z88dk including z88dk-ticks, PowerShell | `make test` |
| Native emulator | CMake 3.20+, C11 compiler; Windows: Visual Studio C++ workload and Windows SDK | `make emulator`, `make test_emulator` |
| ATtiny861A input adapter | GNU Make, AVR GCC, AVR Binutils, Windows PowerShell | `make attiny_input_adapter` |
| ATtiny ISP programming | AVRDUDE plus a supported programmer/driver | `make attiny_input_adapter_program` |
| CPU GAL equation compilation | GAL WinCUPL at `C:\Wincupl` | Build the CPU-local `.PLD` project and produce `.JED` |
| ATF1504 CPLD equation compilation | WinCUPL2 at `C:\WinCUPL2` | Build `JRE8MMU.wcp` and produce `.JED` |
| GAL, EEPROM/ROM, and ATtiny programming | XGPro and the matching programmer/USB driver | Select the exact device, load `.JED`, `.BIN`, or `.HEX`, program, and verify |
| ATF1504 JTAG programming | ATMISP7 for JED-to-SVF, OpenOCD, FT232H, Zadig/WinUSB | Play the generated `.svf` with OpenOCD |
| Optional command-line EEPROM programming | `minipro` for a supported TL866 | `make install` |
| Editing | Git and VS Code with Microsoft C/C++; CMake Tools for emulator editing | Optional but recommended |

Windows PowerShell 5.1 is included with supported Windows versions. Linux and
macOS builds require PowerShell 7's `pwsh` command because the makefile uses the
same validation, staging, and reporting scripts on every host. Python, Node.js,
CMake, and Java are not required for guest OS/firmware builds. The optional
native emulator uses CMake as its single build and test definition.

## Planned 6809, 8088/8086, and 68000 toolchains

The first evaluation choices are CMOC + LWTOOLS for 6809 (WSL2/Cygwin),
Open Watcom v2 for 8088/8086 (native Windows), and bare-metal m68k-elf GCC
for 68000 (native Windows package or WSL). Alternatives include GCC6809,
IA-16 GCC, and vbcc/vasm/vlink. These ports have no system build targets yet.

[Planned CPU Toolchains on Windows 11](docs/toolchains/PLANNED_CPU_TOOLCHAINS.md) compares
options, links to project downloads/manuals, defines the optional tool-root
layout, and lists the startup, linker, runtime, and ABI work still required.
Add optional native tool folders to this terminal with:

```powershell
. .\scripts\utils\activate_toolchain.ps1 -IncludePlanned
.\scripts\validation\check_planned_toolchains.ps1 -Target 808x
# For CMOC installed inside an existing WSL distribution:
.\scripts\validation\check_planned_toolchains.ps1 -Target 6809 -WslDistribution Ubuntu
```

The opt-in discovery checks do not install tools or validate generated ROMs.
Current 6502, Z80, and AVR build requirements remain as shown above.

## Portable command-line tools

### GNU Make

`make.exe` must be available before any makefile target can run. A portable
Windows build may be extracted under `C:\JRE8BOS-Tools\make`; package-manager
installations are also fine and may remain in their managed location.

Verify:

```powershell
make --version
```

### cc65 for 65C02

Download a current Windows snapshot from the official
[cc65 site](https://cc65.github.io/getting-started.html) and extract it directly
as `C:\JRE8BOS-Tools\cc65`. The official snapshot is designed to run from an
unpacked directory whose path contains no spaces.

Verify:

```powershell
cl65 --version
```

### z88dk for Z80

Download a Windows binary package from the official
[z88dk project](https://github.com/z88dk/z88dk). Extract it as
`C:\JRE8BOS-Tools\z88dk`. z88dk requires its `bin` directory on `PATH` and
`ZCCCFG` pointing to `z88dk\lib\config`; the activation script sets both.

Verify with a target because bare `zcc --version` also prints usage:

```powershell
zcc +z80 -specs
```

### AVR toolchain and AVRDUDE

Extract the standalone AVR 8-bit GNU toolchain as
`C:\JRE8BOS-Tools\avr8-gnu-toolchain`. It must contain `bin\avr-gcc.exe`,
`bin\avr-objcopy.exe`, and `bin\avr-size.exe`. Microchip describes the
standalone toolchain on its
[AVR toolchain page](https://www.microchip.com/en-us/development-tool/atmel-avr-toolchain-for-windows).

Download a Windows ZIP from the official
[AVRDUDE releases](https://github.com/avrdudes/avrdude/releases) and extract its
contents under `C:\JRE8BOS-Tools\avrdude`. Keep `avrdude.conf` with the
executable.

Verify:

```powershell
avr-gcc --version
avr-objcopy --version
avr-size --version
avrdude --version
```

See [docs/toolchains/AVR_TOOLCHAIN_WINDOWS.md](docs/toolchains/AVR_TOOLCHAIN_WINDOWS.md) for firmware
and programmer-specific notes.

### OpenOCD, Zadig, and minipro

OpenOCD and Zadig are portable and fit the unified root. A standalone Windows
OpenOCD distribution such as
[xPack OpenOCD](https://github.com/xpack-dev-tools/openocd-xpack/releases) can
be extracted under `openocd`. Put Zadig under `zadig`; it does not need to be on
`PATH`.

`minipro` is optional and only used by the `make install` EEPROM target. Place a
Windows executable and its required runtime files under `minipro`, or use XGPro
manually instead.

## Windows hardware-production tools

The validated machine keeps installer-managed applications in their installed
locations and portable utilities in `C:\JRE8BOS-Tools`:

| Tool | Location | Purpose |
| --- | --- | --- |
| WinCUPL | `C:\Wincupl\WinCupl\Wincupl.exe` | Compile the CPU-local GAL `.PLD` equations and generate `.JED` files |
| WinCUPL2 | `C:\WinCUPL2\WinCUPL.exe` | Compile and fit the ATF1504 CPLD project and generate its `.JED` file |
| XGPro | `C:\Xgpro\Xgpro.exe` | Program GALs, EEPROM/ROM devices, and the ATtiny861A with a TL866/T48/T56-class programmer |
| ATMISP7 | `C:\ATMISP7\ATMISP.exe` | Convert the ATF1504 `.JED` programming data to an OpenOCD-compatible `.SVF` operation |
| OpenOCD | `C:\JRE8BOS-Tools\openocd\bin\openocd.exe` | Send the `.SVF` to the ATF1504 over FT232H JTAG |
| Zadig | `C:\JRE8BOS-Tools\zadig\zadig-2.9.exe` | Assign the WinUSB driver to the FT232H interface used by OpenOCD |

The OpenOCD package is xPack 0.12.0-7 for Windows x64. Its downloaded archive
was verified against the published SHA-256 value
`6bfd3c97135aafef8affc9af1acf34fd0e2b9ca26044506f6abd7f95b7630052`.
The Zadig executable has a valid `Akeo Consulting` Authenticode signature.

### GAL workflow

1. Open the CPU-specific project under `src\firmware\IO\6502` or
   `src\firmware\IO\Z80` with the GAL WinCUPL installation.
2. Compile, simulate where applicable, fit, and generate the `.JED` file.
3. Start XGPro and select the exact GAL device and package installed on the
   board; do not rely only on a similar family name.
4. Load the generated `.JED`, program the device, and run XGPro's verify step.

### EEPROM/ROM workflow

1. Build the required CPU ROM with `make rom_6502` or `make rom_z80`.
2. In XGPro select the exact EEPROM/ROM device; the current command-line
   `minipro` target assumes an `AT28C256`.
3. Load the matching `output\rom\<cpu>\rom_burn.bin`, program, and verify.
4. Confirm the image belongs to the CPU board before installing the chip.

### ATtiny861A workflow

1. Run `make attiny_input_adapter`.
2. In XGPro select the exact ATtiny861A device and package.
3. Load `output\attiny\input_adapter_attiny861a.hex` into flash.
4. Leave fuses at factory/default settings unless the firmware documentation
   explicitly changes the clock or brown-out configuration.
5. Program and verify. Isolate the board's host interface from PB0/PB1/PB2 and
   RESET while using an external programmer.

### ATF1504AS CPLD workflow

1. Open `src\firmware\MMU\Common\JRE8MMU.wcp` in WinCUPL2 and compile
   `JRE8MMU.PLD` for `F1504ISPPLCC44` with the JTAG option.
2. Confirm fitting succeeds and generate `JRE8MMU.jed`.
3. Use ATMISP7 to create a real programming `.SVF` from the `.JED`. An SVF
   containing zero operations is invalid.
4. Connect the FT232H JTAG adapter. Use Zadig to assign WinUSB to the correct
   FT232H interface; this replaces its serial/VCP driver for that interface.
5. Connect TDI, TMS, TCK, TDO, target ground, and the required target power or
   reference voltage. Begin at a 400 kHz adapter speed.
6. Run the OpenOCD command documented in
   [ATF1504AS_PROGRAMMING.md](docs/wiring/complete/ATF1504AS_PROGRAMMING.md).
   The expected ATF1504AS JTAG ID is `0x0150403f`.
7. Power-cycle the board and verify memory banking. Do not use the documented
   12 V recovery procedure unless deliberately recovering a locked part.

XGPro is the validated path for GAL, EEPROM/ROM, and ATtiny programming. The
validated ATF1504AS path remains WinCUPL2, ATMISP7, OpenOCD, and FT232H JTAG.

## Installer-managed GUI tools

Do not move an installed application directory after installation. These tools
may be pointed at `C:\JRE8BOS-Tools` during installation if their installer
supports a custom destination; otherwise leave them in the installer-managed
location:

- GAL WinCUPL and its device fitters;
- CPLD WinCUPL2 and its ATF1504 fitters;
- ATMISP7;
- XGPro/TL866 software and USB drivers;
- Git for Windows;
- standard VS Code.

WinCUPL currently uses absolute fitter paths and registry/configuration state,
so consolidating it by moving files after installation is likely to break the
fitter. ATMISP7 and programmer applications have similar driver and registry
dependencies. Record their installed paths here only if the project begins
calling them from automated scripts.

For a fully self-contained editor, use the official VS Code ZIP build under
`C:\JRE8BOS-Tools\vscode` and create a `data` directory beside `Code.exe`.
That activates VS Code portable mode and keeps extensions under that folder.
The repository's `.vscode` directory is project configuration and must remain
in the repository; it is not an installed tool directory.

## Linux

The straightforward Debian/Ubuntu setup uses distribution packages where they
exist:

```sh
sudo apt update
sudo apt install build-essential cc65 gcc-avr binutils-avr avr-libc avrdude git
```

Install PowerShell 7 using
[Microsoft's instructions](https://learn.microsoft.com/powershell/scripting/install/install-powershell)
so `pwsh` is available. Install z88dk from its complete source archive or clone
it recursively, build it according to its
[official instructions](https://github.com/z88dk/z88dk), and either install it
normally or place it under `$HOME/.local/jre8bos-tools/z88dk`. z88dk needs its
`bin` folder on `PATH` and `ZCCCFG` set to `lib/config`; the POSIX activation
script handles both for the unified layout.

Then run:

```sh
. ./scripts/utils/activate_toolchain.sh
make 6502
make z80
make attiny_input_adapter
```

Other Linux distributions may use equivalent packages. WinCUPL and ATMISP7 are
Windows applications; retain a Windows machine or VM for the validated PLD
flow. OpenOCD is available from normal Linux package managers.

## macOS

Install Apple's command-line tools and the available Homebrew packages:

```sh
xcode-select --install
brew install cc65 avrdude powershell
brew tap osx-cross/avr
brew install avr-gcc
```

The system `make` is sufficient for this makefile. Install a current z88dk
macOS binary package, or build its complete source archive, under
`$HOME/.local/jre8bos-tools/z88dk`. Official releases may provide different
binaries for Intel and Apple Silicon, so select a package matching the host or
build from source.

Activate and build with the same commands as Linux:

```sh
. ./scripts/utils/activate_toolchain.sh
make 6502
make z80
make attiny_input_adapter
```

VS Code portable mode is supported on macOS as well, although the standard
application plus Homebrew-managed command-line tools is usually easier to
maintain. As on Linux, use Windows or a Windows VM for the existing WinCUPL and
ATMISP7 flow.

## VS Code configuration

Open the repository folder or `jre8bos.code-workspace` and install the recommended
extensions when prompted. Both entry points use `.vscode` settings and tasks.
No AI extension or agent-specific setup is required.

The checked-in C/C++ configurations cover:

- `Z80 System` / `Z80 App`, with `_Z80` and the corresponding image definition;
- `6502 System` / `6502 App`, with `_6502` and the corresponding image definition;
- `ATtiny861A`, with the AVR device definition and `-mmcu=attiny861a`;
- `Emulator`, using actual build flags from CMake Tools after **CMake: Configure**.

Select the desired configuration with **C/C++: Select IntelliSense Configuration**.
Guest configurations use the cross-toolchain headers and editor-only calling
convention definitions. They disable compiler querying because cc65 and z88dk
cannot answer GCC/MSVC discovery requests. IntelliSense assists editing; the real
cross-compiler builds enforce the guest's 16-bit types and memory limits.

For another SDK location, change `env.toolRoot` once in
`.vscode/c_cpp_properties.json`. On Linux/macOS use your portable SDK root and
set `env.exe` to an empty string; for package-manager installations, adjust the
SDK include paths and use `avr-gcc` as the AVR compiler path.

New Windows terminals activate the toolchain automatically, respecting inherited
`JRE8BOS_TOOLROOT` and existing PATH tools. Build/test tasks activate it in their
own process as well. After changing that environment variable, restart VS Code.
On Linux/macOS, launch `code .` from a terminal with the toolchain activated.

**Ctrl+Shift+B** runs **Build All**. **Tasks: Run Test Task** runs **Test All**.
Use **Tasks: Run Task** for individual builds/tests, memory validation, sizes,
or cleaning. The emulator's CMake project is configured separately with
**CMake: Select a Kit** and **CMake: Configure**; CMake Tools then supplies native
IntelliSense and CTest discovery. Select `jre8emu` or `jre8emu-desktop` as the
CMake launch target for native debugging. Generated files remain under `output/`.

No configure, build, programming, or emulator launch runs automatically on open.
Hardware programming remains an explicit command; see the programming sections.

## Build and validation

From the repository root:

```powershell
. .\scripts\utils\activate_toolchain.ps1
make 6502
make z80
make attiny_input_adapter
make test
make test_emulator  # optional native emulator build and tests
```

The CPU targets build ROM, `STAGE0.BIN`, `SYSTEM.BIN`, and all `.COM` apps;
stage SD-card trees under `output\sd`; and run memory-map validation. Generated
files stay under `output`.

Useful narrower targets include:

```powershell
make rom_6502
make rom_z80
make system
make validate
make size
```

## Programmable logic

The repository stores WinCUPL sources and generated programming files under
`src/firmware/IO` and `src/firmware/MMU`. They are not currently rebuilt by the
top-level makefile. Use WinCUPL for `.PLD` compilation and fitting. For the
ATF1504, follow
[ATF1504AS programming notes](docs/wiring/complete/ATF1504AS_PROGRAMMING.md) for
the validated WinCUPL2, ATMISP7, OpenOCD, and FT232H sequence.

## Before contributing

Run the builds affected by the change. For shared OS, app, driver, ABI, or
makefile work, run both:

```powershell
make 6502
make z80
```

Keep generated `output` artifacts out of source changes. Update the relevant
architecture, ABI, memory-map, wiring, or roadmap document when behavior or
hardware contracts change.
See [Development conventions](docs/DEVELOPMENT.md) for the shared engineering
rules and recorded hardware constraints. Profiling, compiler sweeps, and planned
CPU discovery scripts are optional specialist tools; ordinary contributions use
the make targets above.
