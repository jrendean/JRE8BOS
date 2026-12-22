# JRE8BOS Windows emulator

Extract the entire ZIP into a writable folder on Windows x64. The executables
include the MSVC runtime; Visual Studio and a separate VC runtime installation
are unnecessary. Windows PowerShell is needed for the launcher and image builder.

Supply your own matching 32 KiB ROM and SD image for either existing CPU board:

```powershell
./run.ps1 -Machine 6502 -Rom C:/JRE8BOS/6502/rom_burn.bin -SdImage C:/JRE8BOS/6502/sdcard.img
./run.ps1 -Machine z80 -Rom C:/JRE8BOS/z80/rom_burn.bin -SdImage C:/JRE8BOS/z80/sdcard.img
```

For headless execution, from this folder:

```powershell
./jre8emu.exe --machine 6502 --rom C:/JRE8BOS/6502/rom_burn.bin --sd-image C:/JRE8BOS/6502/sdcard.img --cpu-hz 10000000 --cycles 50000000
```

ROMs, STAGE0, SYSTEM and applications are not bundled. To build an SD image
from an existing staged guest folder, use `scripts/create_sd_image.ps1 -Source
C:/JRE8BOS/output/sd/6502 -Destination C:/JRE8BOS/6502/new.img`. The destination
must be new. The desktop Settings dialog also invokes this image builder.
Configure the other CPU's ROM/image in Settings before switching profiles.

The **Storage** menu saves or reloads SD write overlays. The base image is
read-only; save changes explicitly to retain them across sessions. **State**
saves/loads snapshots, steps instructions and records inputs. Snapshots require
the same CPU, ROM and base SD image. Settings are local to this package under
`emulator/settings.local.ini`. Closing a session prompts for unsaved SD changes.

See `emulator/README.md` for input, audio, replay and debugger commands, and
`emulator/docs/ACCURACY.md` for model limitations. Timing, installed VERA
compatibility and full CPU conformance are not physically verified. Shipped
profiles use polling and leave CPU interrupts disconnected.

`THIRD_PARTY.md` preserves source attribution and unresolved provenance. CPU
headers with embedded credits and zlib notices are under
`emulator/third_party/chips/`; VERA reference notices are under
`emulator/third_party/vera-reference/`. The representative LCD font's source
and license remain unidentified; this local package is not a licensing clearance
or a published release. Repository-only links in the records require the source
checkout. Do not infer licensing terms for project-authored code from dependency
licenses.
