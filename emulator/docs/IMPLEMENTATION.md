# Ordered implementation slices

Current acceptance, 2026-12-22: [WORK_STATUS](WORK_STATUS.md) records the
completed existing-system LCD/RTC, SD persistence, debugger/snapshot/replay
batch and remaining accuracy/delivery work. Checkpoints below retain their
historical scope; open items superseded by that record are no longer blockers.

This is the execution sequence agreed for emulator-first work while hardware
is unavailable. The top-level `emulator/` folder is the current location;
`src/` remains the guest tree. Do not reorganize the guest sources as part of
host bring-up. C11 is selected for the core; CMake describes the portable build
and `build.ps1` discovers/initializes Windows MSVC from normal PowerShell without
requiring CMake. Native MSVC tests and CMake/CTest are verified after the Visual
Studio C++ workload update; WSL is an optional portability-test environment.

1. **Foundation (initial slice).** Establish independent builds, headless CLI,
   board identities and bus/device boundaries. Implement functional decode and
   MMU address translation from current equations and test actual SRAM aliases,
   reset overlay, all banks and boundaries. Keep clocks/parts that need physical
   confirmation explicit. Done for the limited completed-access model; see the
   accuracy matrix. CPU phases and a scheduler are not part of this first slice.
2. **Time and CPU selection.** Audit independent W65C02S core candidates for
   exact CMOS variant, license, bus-phase callbacks, dummy accesses, decimal
   flags, RDY, reset/IRQ/NMI and conformance evidence. Pin the selected version;
   do not assume X16's CPU core will be used. Add integer/rational clock domains,
   deterministic edge ordering, device deadlines and traces. Acceptance: CPU
   vectors and reset bus sequences, with no ROM-specific host shortcuts.
   Checkpoint: W65C02S core selected/pinned and cycle adapter, rational clocks,
   ordered scheduler, CSV traces and targeted reset/opcode/interrupt tests are
   implemented. See [CPU selection](CPU_SELECTION.md). Full independent CPU
   conformance, half-phase pins and reset/RDY accuracy remain open.
3. **Real ROM and serial.** Add strict ROM file/size/hash handling, a timed
   16550 model and headless serial injection/capture. Wire CPU transactions to
   the real board map and MMU control edge. Acceptance: real 65C02 ROM reset
   reaches diagnostics, prints to UART and accepts serial commands. Log the
   boot artifacts and timing gaps. This is the first executable guest milestone.
   Checkpoint: exact-size ROM loading, timed UART, byte capture and timed file
   input now work. The real ROM reaches its monitor without SD and the resident
   shell with SD. Interactive desktop serial and runtime hash manifests remain
   open; framing is character-level rather than serial-pin-level.
4. **VERA/SPI reuse audit and integration.** Inspect X16 video, PSG/PCM, SPI and
   SD-related files/dependencies at a pinned commit. Keep notices and patches
   under `third_party/`. Match installed VERA register/version/clock behavior;
   unresolved FPGA details remain gaps. Separate device logic from X16 maps,
   ROM hooks, SDL, host input and host-filesystem interception. Bring up register
   and SPI transfers first, keeping video/audio clocks advancing headlessly.
   Acceptance: register vectors, SPI chip-select/transfer/busy timing, and no
   X16-specific device dependencies in the JRE8BOS machine bus.
   Checkpoint: independent initial VERA register/VRAM/SPI model boots the current
   guest. Original RTL contradicts guest slow/Auto-TX constants; see
   [SPI review](../../docs/hardware/VERA_SPI_REVIEW.md). No X16 code imported yet. Rendering,
   PSG/PCM, reset/CDC/raster accuracy, FX and version identification remain open.
5. **Raw SD and unmodified boot.** Add sector backend with read-only base and
   disposable write overlays, then real SD command/response/data state beneath
   VERA SPI. Generate deterministic FAT images from `output/sd/6502`. Acceptance:
   ROM reads FAT, loads `STAGE0.BIN`, reclaims ROM, loads `SYSTEM.BIN`, reaches
   shell, lists files and launches a diagnostic. No host shortcut for loading
   guest files. Include failure, block round-trip and MMU restoration fixtures.
   Checkpoint: the deterministic FAT16 builder and SPI/SD model boot the current
   65C02 ROM/STAGE0/SYSTEM unchanged. DIR, DATE and BANK VERIFY pass a scripted
   smoke test. SD writes use volatile overlays. Full protocol coverage, realistic
   card capacity/power timing and persistent overlays remain open.
6. **Z80 parity.** Audit/pin a bus-phase Z80 core; wire its separate memory/I/O,
   reset, refresh, waits, HALT and interrupts to the same devices. Use its own
   ROM and staged image. Acceptance: the same ROM-to-shell/disk/app and bank
   workloads pass, including physical aliases and fixed-memory protection.
   Checkpoint: pinned Z80 core and T-state adapter implemented; real Z80
   ROM/STAGE0/SYSTEM boot unchanged and DIR/DATE/BANK VERIFY pass on Windows.
   Prefix, WAIT/HALT, refresh, MMU and IM0/1/2/EI/NMI fixtures pass. Physical
   reset, BUSREQ/BUSACK, exact CPU variant and full conformance remain open.
7. **Remaining shared devices.** Add both wired 8255s, real LCD bus/busy/CGRAM,
   UART-driven LEDs, MCP7940N open-drain I2C and power/battery domains, and
   ATtiny host-protocol input (then actual firmware execution). Verify complete
   installed-part behavior, including currently unused registers/features.
   Acceptance: unchanged LED/LCD/DATE/I2C/INPUT/BANK diagnostics and FAT RTC
   timestamps on both boards, plus independent rollover/edge/overflow fixtures.
   Checkpoint: mode-0 8255s, initial LCD nibble/DDRAM/CGRAM model, ATtiny packet
   transport and MCP7940N calendar/I2C/SRAM are implemented. Device unit tests
   and both boards' DATE work. Advanced RTC, adapter firmware and LCD
   behavior/timing remain open.
8. **Desktop and VERA presentation.** Implement the three separate windows;
   serial can be shown as soon as slice 3 works, with VERA/front-panel displays
   added as their models become usable. Add VERA text/tiles/bitmap/sprites,
   PSG/PCM speaker output, PS/2 keyboard/mouse routed by VERA focus, and four
   host-gamepad/keyboard SNES ports. Acceptance: focus/disconnect release tests,
   diagnostics and existing game using unchanged guest binaries on both boards.
   Checkpoint: native Win32 three-window desktop, live serial input/ANSI screen,
   LEDs/LCD view, pause/reset/speed/mute, snapshot text/tile/bitmap/sprite rendering,
   sample-level PSG/PCM and WinMM speaker output implemented. Focused US keyboard,
   mouse and four XInput/one selectable keyboard SNES port use adapter packets.
   Both boards pass desktop boot plus DIR through serial and adapter keyboard.
   Renderer/input/audio fixtures pass. Interactive gamepad/speaker checks,
   physical raster/fetch timing, noise phase, full LCD/RTC, actual AVR/PS2
   execution and installed VERA compatibility remain open.
   Settings checkpoint: both profiles default to the user-confirmed 10 MHz,
   offer 1/2/4/8/10/12/16/20 MHz, persist all machine/window/input/file preferences
   separately, and restart on CPU selection. Serial is optional/hidden by default.
   ROM/SD/stage pickers and explicit new-image building preserve real SD boot.
   VERA follow-up: rev4 VGA line/blank/status timing, collision masks, AFLOW and
   reserved CTRL-bit behavior now work headlessly. Both 10 MHz boards run VERA
   diagnostics and GAME /verify, including PSG frame waits/routing, graphics,
   adapter movement and text restoration. Physical IRQ wires remain disconnected.
   UI paints are buffered; live panel updates are throttled and skip unchanged
   paused state without invalidating settings controls.
   LCD presentation checkpoint: a side-effect-free 5x8 dot renderer now follows
   the guest's 20x4 offsets, with CGRAM aliases, display-off, underline cursor
   and virtual-time blink. The information area uses the native panel background.
   Printable ASCII is representative; installed CGROM/geometry still need
   confirmation. Next device work is LCD shift/read-data semantics and RTC
   alarm, oscillator and battery/power behavior, with unchanged guest diagnostics.
9. **Debugging, replay and accuracy closure.** Add side-effect-free debugger,
   versioned complete snapshots, input replay and state/frame/audio hashes.
   Compare CPU/device traces against independent vectors now and physical
   captures when available. Promote individual matrix entries only with
   evidence; successful boot alone never establishes cycle accuracy.
10. **Additional boards and packaging.** Add 6809, 8088, 8086 and 68000 as their
    wiring/ABI/toolchains become defined, sharing device models. Package Windows
    builds, dependency notices and limitations; retain portable headless CI.

Every slice ends with a runnable/testable result and an updated accuracy matrix.
Any new system functionality must have corresponding model/acceptance coverage
or an explicit linked emulator backlog item. Guest-only features run unchanged;
the emulator models the hardware they use, not copies of OS services.
