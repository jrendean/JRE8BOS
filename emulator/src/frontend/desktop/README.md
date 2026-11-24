# Native Windows desktop

Built by `emulator/build.ps1` as `output/emulator/msvc/jre8emu-desktop.exe`.
Launch with `emulator/run.ps1`; see the emulator README for controls and limits.
Uses Windows SDK Win32/GDI, WinMM and dynamically loaded OS XInput 9.1.0.
No third-party desktop runtime, NuGet package, SDL or .NET workload is required.

CPU profiles persist in `emulator/settings.local.ini`, with 10 MHz and serial
hidden by default. The UI offers 1/2/4/8/10/12/16/20 MHz, CPU selection, serial
visibility and a file/settings dialog. CPU selection creates a validated fresh
machine/runner before replacing the old session under the lock. The runner
stays at its heap address because scheduler callbacks refer to it. Failed loads
retain the current machine. Frequency changes reschedule the next CPU edge
without resetting registers/RAM or moving virtual time backwards. Each profile
also stores turbo, mute, keyboard SNES port, ROM/SD image/STAGE0/SYSTEM/staging
paths. Switching CPUs discards the old volatile SD overlay; Reset preserves it.

The stage-file pickers feed the deterministic FAT builder through Windows
PowerShell `-File` with hidden console and literal path arguments. Build new
images explicitly; no guest files are loaded directly by the host. INI saves
use a temporary sibling file and replace the settings file only after all
sections are written. `--settings FILE` and smoke isolation keep tests away
from user preferences.

The worker advances the shared core in bounded batches. A critical section
serializes machine access, UI snapshots and input injection. UI timer callbacks
poll four gamepads, drain host audio and repaint. A full worker yield prevents
turbo mode from starving UI input. Real-time pacing caps catch-up debt; slow
hosts slow virtual time. The timer resolution request is balanced on exit.

VERA rendering is a side-effect-free register/VRAM snapshot; minimizing or
occluding windows does not stop emulation, audio generation or SPI. Host sound
uses six 20ms stereo buffers and a bounded queue. Mute/turbo discard playback
only. Guest PCM FIFO/PSG phases continue in the core even without a host device.

Focused physical keys map to US set-2 translation at the ATtiny host-protocol
tier. Mouse movement/buttons and four SNES states use the same 32-bit packet
queue and real GPIO latch/clock/data/ready transport. Focus loss drops unsent
host events and queues releases; already-delivered adapter packets remain in
order. Host queue overflow is visible on the panel. Actual AVR execution and
PS/2 bit timing remain open. XInput devices use fixed positional mappings;
one selectable keyboard controller port can be combined with a host controller.

`--smoke-test NEW_REPORT` runs a bounded turbo acceptance case, paints all
windows, injects DIR through window messages on both input paths, writes the
report and BMP previews, and exits. Failure returns nonzero. The public
`tests/smoke_desktop.ps1` wrapper supplies absolute paths and checks base-image
preservation. Physical gamepad hotplug/focus, audio-device changes and audible
output still need interactive validation.
