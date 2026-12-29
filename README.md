# JRE8BOS

JRE8BOS is a small multi-CPU operating system and hardware project for
home-built retrocomputers. The currently implemented systems are 65C02 and Z80
machines with a shared command environment, FAT storage through VERA SD, video,
serial console, banked RAM, an ATtiny input adapter, and an MCP7940N real-time
clock.

The 65C02 system is running on manufactured PCBs. The Z80 and 65C02 software
share the same OS-facing interfaces while keeping CPU-specific startup, I/O,
and assembly code under `src/platform/`.

## Build

Start with [Getting started](GETTING_STARTED.md) for tool installation and VS Code.
Use the [documentation index](docs/README.md) for subject guides and completed reports.
Open this folder or `jre8bos.code-workspace`; both use the same editor settings.

```text
make help
make 6502
make z80
make test
```

`make test` runs BASIC, control, FAT, PSG, and SD-image tooling regressions.
The optional native emulator has separate `make emulator` and
`make test_emulator` targets. In VS Code, **Ctrl+Shift+B** builds both CPUs;
**Tasks: Run Test Task** runs the combined regression suite. Individual targets
are available under **Tasks: Run Task**.

Build products are written under `output/`. Ready-to-copy SD-card trees are in
`output/sd/6502` and `output/sd/z80`.
[PC-to-SD serial upload](docs/tools/SD_UPLOAD.md) transfers files up to 65535 bytes
after the initial CPU-specific SDRECV.COM installation.
After staging, each CPU's emulator `output/images/<cpu>/sdcard.img` is refreshed
automatically. `emulator/run.ps1` also checks for manual staging edits before
launching. To refresh directly, run `scripts/build/update_emulator_sd.ps1`; unchanged
images are skipped. Close sessions using an image before rebuilding it.

Host checks: `make test_control` covers input/cancellation/VERA regressions;
`make test_fat` covers FAT copy and memory-workspace regressions on both CPU
compilers. `make test_psg` checks audio diagnostic programming and cleanup on
both compilers. `make size` reports resident room and the tightest 6502 app reserves.

The owner confirmed the [updated ROM font and BASIC](docs/WORK_STATUS.md#physical-rom-and-basic-confirmation) on both boards.
See the [SD program guide](assets/basic/README.md),
[build/run instructions](src/apps/os/basic/README.md) and
[implemented/planned language profile](docs/basic/BASIC_COMPATIBILITY.md).
It includes string/array and shared input, frame, bitmap and PSG bindings;
the broader language plan and performance work remain open. [VI.COM](docs/apps/VI.md)
provides the accepted initial edit/save/run workflow. `make test_vi` runs its
both-CPU model and guest checks using the existing emulator library.
`make test_basic` runs the shared engine fixtures. Emulator feature work is
[paused with a resume backlog](emulator/docs/PAUSED.md).

[MODPLAY](docs/audio/MODPLAY.md) plays native MOD/PCM music. The low-rate proof is hardware-accepted; the wider-file mono upgrade is hardware-accepted on both boards. The 12207/6104-Hz stereo update passes full-song automatic tests and its bounded hardware checks are accepted on both systems.

The preceding accepted MOD batch added tone slides/vibrato/fine volume/pattern delay, a live
VERA text panel and a [dedicated optimization review](docs/completed/audio/MODPLAY_OPTIMIZATION.md).
Its focused hardware checks pass on both systems (2026-12-04); background game music remains a future task.
The accepted [PCM scrub](docs/completed/audio/PCM_PERFORMANCE.md) raises stereo rates to
19836/9155 Hz on 6502/Z80; full-song automatic checks pass, with its small
[hardware checks](docs/audio/MODPLAY.md) accepted on both systems (2026-12-04).
[GAMECFG](docs/games/GAME_SETTINGS.md) supplies shared saved control preferences; its persistence/reset check is accepted on both boards.

[BRICK RUN](docs/games/BRICKRUN.md) is the first playable standalone game candidate for both CPUs. It uses shared native SDK services directly and ships as one GAMES/BRICKRUN.COM; the current hardware gameplay/mouse batch is accepted; release hardening remains.

[BOS BREACH / RAYCAST](docs/games/RAYCAST.md) is an original first-person arena
game for both CPUs: textured walls, sentinel combat, keycard/security door,
health pickups, minimap, title/help and an exit objective. Build/stage with
`make raycast`, then run `GAMES/RAYCAST`. Install its matching COM and two OVLs
together. The prototype and improved foreground redraw have user feedback;
fine turning and combat feedback have user feedback. The latest equivalent-output
performance update is validated in both emulators. [Measurements and packages](docs/games/RAYCAST_RESPONSIVE.md).

[SIEVE](docs/performance/SIEVE.md) runs repeated C/assembly prime benchmarks with one command,
compact VSYNC results and app-specific compiler profiles. Both-CPU emulator
checks pass; baseline physical results match the emulator exactly on both boards (2026-12-04).

## Repository Layout

```text
src/                 OS, apps, drivers, platform code, and programmable logic
docs/                architecture, ABI, SDK, roadmap, tests, and hardware notes
docs/completed/      fully completed implementation and hardware plans
docs/wiring/         active wiring and future CPU bring-up plans
docs/wiring/complete legacy wiring history and operational references
scripts/             build, validation, reporting, and asset-generation tools
emulator/            Windows desktop/headless emulator, shared models, tests
output/              generated binaries and staged SD-card trees
```

## Documentation

- **[New contributor: understand the project without an AI assistant](docs/CONTRIBUTOR_GUIDE.md)**: reading path, source map, reproducible checks, evidence and human handoffs.

- [BASIC documentation and evidence](docs/basic/README.md): language, release
  scope, input and performance reports, and measurement CSVs.

- [BASIC language reference](docs/basic/BASIC_REFERENCE.md): complete current keywords,
  syntax, numeric rules, JRE8BOS commands, file behavior, errors and examples.

- [Getting started](GETTING_STARTED.md): required toolchains, unified Windows tool folder, VS Code, builds, and programming tools.
- [Development conventions](docs/DEVELOPMENT.md): shared project rules, hardware constraints, and implementation notes for all contributors.
- [Architecture](docs/ARCHITECTURE.md): system structure and source layout.
- [ABI](docs/ABI.md): boot services, OS vectors, memory maps, and app contract.
- [Memory layout](docs/MEMORY_LAYOUT.md): measured platform memory organization.
- [SDK](docs/SDK.md): transient application development.
- [Interrupt architecture](docs/hardware/INTERRUPT_ARCHITECTURE.md): proposed interrupt uses, hardware adaptation, CPU-specific limitations, and implementation order.
- [Roadmap](docs/ROADMAP.md): active and future work.
- [Next work](docs/NEXT_WORK.md): current quick wins, shared foundations and the
  standing performance/memory/code-size workstream.
- [Documentation index](docs/README.md): current subject guides and completed
  investigations with their evidence.
- [Work status](docs/WORK_STATUS.md): reconciled milestones, completion boundaries
  and separate hardware acceptance.
- [Completed milestones](docs/COMPLETED.md): implemented baseline and document lifecycle.
- [BASIC, game, and emulator plans](docs/SOFTWARE_DELIVERY_PLAN.md): delivery tasks, proposed file layout, dependencies, and design questions.
- [Emulator](emulator/README.md): host build, ROM execution, current limitations, and ordered implementation steps.
- [Boot smoke test](docs/BOOT_SMOKE_TEST.md): hardware boot validation.
- [Wiring notes](docs/wiring/README.md): active plans and completed hardware documentation.

## License

Copyright (c) 2026 JR Endean, for project-authored portions.

Project-authored code and documentation are licensed under the GNU General
Public License **version 3 only** (`GPL-3.0-only`); see [LICENSE](LICENSE) and
[copyright/license scope](COPYRIGHT.md). Existing third-party notices and
subfolder licenses remain applicable; see [THIRD_PARTY](THIRD_PARTY.md) for retained
terms and the completed provenance dispositions.

Individual file headers are optional; this repository uses root/subfolder
notices and preserves original attribution and file bytes.

## Platform Status

- 65C02: manufactured-PCB system operational; VERA, SD, banking, input adapter,
  RTC, date/time, and filesystem commands implemented.
- Z80: operational platform using the shared OS and peripheral model.
- MC68B09P: next planned CPU port; breadboard and software-port plan in
  [docs/wiring/6809_BREADBOARD_BRINGUP.md](docs/wiring/6809_BREADBOARD_BRINGUP.md).
- 8088/8086: independent future breadboard plan in
  [docs/wiring/8088_8086_BREADBOARD_BRINGUP.md](docs/wiring/8088_8086_BREADBOARD_BRINGUP.md).
- 68000: independent future breadboard plan in
  [docs/wiring/68000_BREADBOARD_BRINGUP.md](docs/wiring/68000_BREADBOARD_BRINGUP.md).
