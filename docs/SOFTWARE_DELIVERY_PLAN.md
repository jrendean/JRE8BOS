# BASIC, Complete Games, And Whole-System Emulation

2026-11-25: BASIC is the active workstream. Emulator feature work is paused;
see its [checkpoint and resume backlog](../emulator/docs/PAUSED.md).

Date: 2026-11-14. Status: proposal and actionable backlog; no runtime features
are implemented by these documents themselves. Older unchecked prototype tasks
can be superseded by current code; see [WORK_STATUS.md](WORK_STATUS.md). Paths marked
proposed describe future files, not files already present.

Emulator checkpoint, 2026-11-23: the top-level [host skeleton](../emulator/README.md)
now exists with a C11 build, board/MMU foundation, tests and accuracy tracking.
The W65C02S and Z80 runners boot unchanged ROM/stage/system through VERA SPI/SD
to the resident shell. Timed UART and initial GPIO/LCD/RTC/input-transport models
are present; DIR, DATE and BANK VERIFY pass scripted acceptance tests. Complete
devices and timing remain open. Native three-window desktop, snapshot rendering,
PSG/PCM output and focused input have initial implementations. Follow its
[ordered implementation steps](../emulator/docs/IMPLEMENTATION.md); only
VERA-related X16 code is proposed for reuse, subject to version/license audits.

The objective is three usable deliverables: a BASIC programming environment,
a complete game with shipped assets, and an emulator of the actual JRE8BOS
boards. They should exercise the same OS and peripheral contracts on every
supported CPU. Today that means 65C02 and Z80; future ports are MC68B09P,
8088/8086, and 68000. Portable source produces a separate binary for each CPU.

## Workstreams

| Work | Plan | First useful deliverable | Completion target |
| --- | --- | --- | --- |
| A: portable general-purpose BASIC | [BASIC_PLAN.md](BASIC_PLAN.md) | Expressions, loops, editable programs, ASCII load/save | Published language profile, shared device services, EDIT workflow, examples, both current CPUs validated |
| B: complete game | [GAME_PLAN.md](GAME_PLAN.md) | Playable original brick breaker | Menus, levels, art, sound, three input methods, pause/restart/exit, clean shell return |
| C: system emulator | [EMULATOR_PLAN.md](EMULATOR_PLAN.md) | Headless ROM-to-shell boot with real SD image | Verified CPU/peripheral timing per board profile, desktop views, debugger, replay and regression suite |

## Shared Boundaries And Repository Layout

Preserve `src/` as guest software/firmware. Add a top-level `emulator/` for the
host application with an independent build; do not move working OS code just
to accommodate it. Keep existing app helper paths stable initially. A later
`src/apps/lib/` refactor is justified only when actual reuse warrants it and
must update both toolchains together.

Proposed additions:

```text
src/apps/basic/                 BASIC entry point, portable engine, OS/device adapter
src/apps/games/breakout/        First complete game's model, rendering, assets manifest
src/apps/games/blocks/          Optional later falling-block game
src/apps/app_input_actions.*    App-linked retained keys/buttons/mouse and action mapping
src/apps/app_graphics_session.* App-linked VERA enter/restore/cleanup policy
src/apps/app_media.h            Optional umbrella for shared input/graphics/audio services
src/apps/app_vera_audio.*       Shared app-linked sound/effect services after PSG validation
assets/basic/                  Original example .BAS source
assets/games/breakout/          Original editable art, levels, sound definitions, notices
scripts/generate_breakout_assets.ps1  Reproducible conversion into staged binary assets
emulator/                      Separate host sources, dependencies, build, tests, docs
tests/basic/                   Interpreter language fixtures and expected output
tests/games/                   Deterministic model/replay fixtures
output/emulator/               Generated host executables and test output
output/images/<cpu>/           Generated FAT SD images for emulator use
```

Reuse `app_resource.*`, `app_vera_gfx.*`, `app_platform_vera.*`, and
`app_input.*` in `src/apps/`. LCD and LEDs already have app-local platform
adapters; do not copy register access into BASIC. Proposed new helpers must
retain portable C interfaces and isolate CPU bus access beneath them.

Generated `.COM` files stay in `output/<cpu>/`. Stage `BASIC.COM` under
`output/sd/<cpu>/OS/`, example programs under `BASIC/`, and `BREAKOUT.COM` and
its assets under `GAMES/`. Use FAT 8.3 filenames, for example `BRKLEVEL.BIN`
and `BRKSPR.BIN`. The current build stages OS/UTILS/GAMES only; explicitly add
the BASIC examples directory and complete-game assets to both staging paths.

## Suggested Implementation Order

0. [ ] Implement [cooperative Ctrl-C](CTRL_C_PLAN.md) and validate both serial
   and adapter delivery first. Diagnose VERA PSG/amplifier output before relying
   on sound for any acceptance workload. The first Ctrl-C slice and COPY/MOVE
   file-boundary rollout are hardware-accepted; stress/latency follow-ups remain.
   Review measured memory headroom before expanding resident services. These
   are the immediate priorities.
1. [ ] Inventory existing app contracts and board variants. Record measured
   code/BSS/stack budgets on both CPUs, input event semantics, VERA revision,
   and console graphics ownership. See [SDK.md](SDK.md) and
   [MEMORY_LAYOUT.md](MEMORY_LAYOUT.md).
2. [ ] Prototype BASIC parsing/execution and Breakout's pure C game model on
   the host. Compile early guest vertical slices on both CPUs before selecting
   libraries or making size promises.
3. [ ] Add only the app-linked input, timing, graphics-session, and resource
   helpers needed by those slices. Prefer polling until the separately planned
   [interrupt architecture](INTERRUPT_ARCHITECTURE.md) is implemented.
4. [ ] Deliver the complete first game and BASIC language core independently.
   Use them as acceptance workloads for storage, input, graphics, and cleanup.
5. [ ] In parallel development stages, bring up a deterministic headless
   emulator, one current board at a time, then add the desktop views. Functional
   boot is an early milestone; timing verification continues afterward.
6. [ ] Expand BASIC compatibility and emulated timing coverage. Port the same
   source to each future CPU only after its ABI and board profile are defined.

This ordering does not require implementing all three projects simultaneously.
After those foundations, Breakout is the recommended first complete game because it extends existing
working helpers and exercises keyboard, mouse, and SNES naturally.

## Cross-Cutting Tasks And Decisions

- [ ] Define app-linked capability queries or a compact platform descriptor:
  LED count, LCD geometry/presence, VERA revision/features, input support,
  banked storage, and available timing sources. Do not assume a disconnected
  device can always be detected safely; allow board-profile declarations.
- [ ] Define graphics-session ownership and restoration, including text layers,
  palette/font contents, scroll state, sprites, audio, and the shell cursor.
  Shell/text-mode output currently mirrors to serial and VERA. Graphics apps
  own VERA; serial becomes optional diagnostics/control and need not mirror
  graphical output. Provide a debug-only serial path that cannot write into
  the active graphical scene; restore shell text policy on exit.
- [ ] Define common app-linked public headers for C games and BASIC bindings.
  Extend `app_input.h`/`app_vera_gfx.h` and add focused action, session, timing,
  and audio APIs; an optional `app_media.h` can include them for convenience.
  Input state must expose raw controls as well as game-specific action mapping.
  A header alone does not provide behavior: share implementations and tests too.
  BASIC wraps these C services; keep resident ABI changes separately measured.
- [ ] Define `EDIT.COM` as a standalone ASCII source editor usable for `.BAS`.
  Begin with Edit/Save/Return/Run; consider QBasic-style integration and an
  original Gorilla-style example after source preservation and app-launch
  contracts work within the transient memory limits.
- [ ] Provide a bounded polling-based frame clock where verified VERA status
  permits it, with timeout/fallback. No CPU-speed-dependent delay loops as the
  finished game clock; no assumption that resident interrupts already exist.
- [ ] Normalize key down/up, navigation, mouse deltas/buttons, SNES state, and
  serial character input into actions while retaining the raw public ABI.
- [ ] Define cleanup checkpoints for success, errors, Ctrl-C, and missing
  assets. Apps release their own objects and restore display/audio before return.
- [ ] Audit make source lists/include paths for nested app directories. Add
  per-app source lists and asset staging, without recursive wildcard linking or
  changes to existing command names.
- [ ] Choose minimal host test/build tools after checking current developer
  setup. Keep host and guest targets independent; document prerequisites.
- [ ] Record artifact sizes and hardware validation separately from emulator
  results; neither successful compilation nor emulator boot proves board timing.

The detailed plans contain further questions and proposed defaults. Resolve
those at the relevant milestone rather than blocking all work up front.
