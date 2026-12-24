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
paths. Settings also select VERA R48.156.1, the observed Z80 FX-read profile
(default on Z80), or legacy rev4, and RTC
presence. Defaults match the user's boards: no RTC on 6502, connected on Z80.
Snapshots restore their saved VERA profile and RTC power/connection state.
Switching CPUs discards the old volatile SD overlay; Reset preserves it.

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

WM_PAINT draws into a retained bitmap and blits a completed image. Top-level
windows and the file-settings dialog clip child controls. Live panel data is
sampled at most every 200ms; only changed live content below the controls is
invalidated. Unchanged paused panels and hidden/minimized views are skipped.
The modal settings dialog has no periodic invalidation. Smoke fixtures check
that paused panels remain unpainted and changed counters do not invalidate the
settings controls. Resize recreates the buffer; cleanup releases its GDI objects.

The default group layout requests 1280x960 VERA client pixels (2x), puts the
520px panel to the right, and optional 300px-tall serial below both. It fits to
the nearest monitor work area. VERA move/resize completion aligns the group;
serial visibility and CPU changes recompute its initial fit. Serial paints a
cursor-following subset of the logical 80x30 terminal rather than clipping off
the prompt. The panel's native controls use COLOR_BTNFACE and the default GUI
font. Live information shares that background and is independently collapsible (ShowInformation per CPU)
and scrolls when needed. Collapsed/hidden live information is not sampled for
timer paints. Real time/Turbo controls host pacing, independently of guest MHz.

The HD44780 view follows the guest driver's 20x4 row layout. A recessed bezel,
green backlight, faint inactive dots and dark active 5x8 dots replace host-font
characters. The side-effect-free LCD helper supplies printable ASCII, CGRAM
aliases, display-off, underline cursor and nominal 270 kHz virtual-time blink.
Extended CGROM characters use a missing-glyph marker until the installed ROM
variant is identified (0xFF is a filled cell). Exact oscillator phase is not
modeled. The helper never advances time or changes busy/address state.
Cursor and blink presentation follow the Hitachi
[HD44780U datasheet, Display On/Off Control](https://cdn-shop.adafruit.com/datasheets/HD44780.pdf).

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
