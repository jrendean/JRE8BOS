# BASIC, Complete Games, And Whole-System Emulation

> Current acceptance, 2026-12-23: the 6502/Z80 VGA emulator phase is done for
> now by user direction. Known Z80 VERA read behavior and other accuracy limits
> remain documented and do not block this acceptance. New hardware, systems
> and platforms require corresponding emulator support or a linked follow-up.
> [Acceptance](../emulator/docs/WORK_STATUS.md) and the remaining non-emulator
> [work items](NEXT_WORK.md#remaining-work-items) supersede older emulator pause,
> resume and completion wording below. This design is not an active task queue.

> Status reconciliation, 2026-12-06: this is the broader delivery design, not the active project queue. The selected integer BASIC milestone, initial VI workflow and playable BRICKRUN are delivered; larger language, EDIT, game polish and full emulator accuracy remain separate. Use [NEXT_WORK](NEXT_WORK.md) for priorities and [WORK_STATUS](WORK_STATUS.md) for acceptance. Old prototype checklists below are historical and may be superseded.

2026-12-02: the selected integer BASIC milestone and initial VI are hardware-accepted on both CPUs. Shared timed PSG core, BASIC/native consumers and physical acceptance are complete on both CPUs (2026-12-03). Broader language, EDIT and complete-game targets remain separate. See [NEXT_WORK.md](NEXT_WORK.md) for the current priorities and
ongoing performance/memory/code-size work. Emulator feature work is paused;
see its [checkpoint and resume backlog](../emulator/docs/PAUSED.md).

Original proposal: 2026-11-14. The core shared services, BASIC bindings and VI
workflow are implemented; the full BASIC, EDIT and complete-game targets remain
open. Writing these documents does not itself implement features. Older unchecked prototype tasks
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
| A: portable general-purpose BASIC | [BASIC_PLAN.md](basic/BASIC_PLAN.md) | Expressions, loops, editable programs, ASCII load/save | Published language profile, shared device services, EDIT workflow, examples, both current CPUs validated |
| B: complete game | [GAME_PLAN.md](games/GAME_PLAN.md) | Playable original brick breaker | Menus, levels, art, sound, three input methods, pause/restart/exit, clean shell return |
| C: system emulator | [EMULATOR_PLAN.md](EMULATOR_PLAN.md) | Headless ROM-to-shell boot with real SD image | Verified CPU/peripheral timing per board profile, desktop views, debugger, replay and regression suite |

## Shared Boundaries And Repository Layout

Preserve `src/` as guest software/firmware. Add a top-level `emulator/` for the
host application with an independent build; do not move working OS code just
to accommodate it. Keep existing app helper paths stable initially. A later
`src/apps/lib/` refactor is justified only when actual reuse warrants it and
must update both toolchains together.

Proposed additions:

```text
src/apps/os/basic/                 BASIC entry point, portable engine, OS/device adapter
src/apps/games/breakout/        First complete game's model, rendering, assets manifest
src/apps/games/blocks/          Optional later falling-block game
src/apps/app_input_actions.*    App-linked retained keys/buttons/mouse and action mapping
src/apps/app_graphics_session.* App-linked VERA enter/restore/cleanup policy
src/apps/common/app_media.h            Optional umbrella for shared input/graphics/audio services
src/apps/app_vera_audio.*       Shared app-linked sound/effect services after PSG validation
assets/basic/                  Original example .BAS source
assets/games/breakout/          Original editable art, levels, sound definitions, notices
scripts/generate_breakout_assets.ps1  Reproducible conversion into staged binary assets
emulator/                      Separate host sources, dependencies, build, tests, docs
tests/basic/                   Interpreter language fixtures and expected output
tests/games/                   Deterministic model/replay fixtures
output/emulator/               Generated host executables and test output
output/emulator/images/<cpu>/           Generated FAT SD images for emulator use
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

0. [ ] Implement [cooperative Ctrl-C](completed/CTRL_C_PLAN.md) and validate both serial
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
3. [x] Add the initial app-linked input, timing, graphics-session, and resource
   helpers; GAME and BASIC consume them. Further services are separate feature
   slices. Prefer polling until the separately planned
   [interrupt architecture](hardware/INTERRUPT_ARCHITECTURE.md) is implemented.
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

- [x] Define the initial app-linked capability queries/platform descriptor:
  LED count, LCD geometry/presence, VERA revision/features, input support,
  banked storage, and available timing sources. Do not assume a disconnected
  device can always be detected safely; allow board-profile declarations.
- [x] Define the initial graphics-session ownership/restoration contract, including text layers,
  palette/font contents, scroll state, sprites, audio, and the shell cursor.
  Shell/text-mode output currently mirrors to serial and VERA. Graphics apps
  own VERA; serial becomes optional diagnostics/control and need not mirror
  graphical output. Provide a debug-only serial path that cannot write into
  the active graphical scene; restore shell text policy on exit.
- [x] Define common app-linked public headers and implementations for C games and BASIC bindings.
  Extend `app_input.h`/`app_vera_gfx.h` and add focused action, session, timing,
  and audio APIs; an optional `app_media.h` can include them for convenience.
  Input state must expose raw controls as well as game-specific action mapping.
  A header alone does not provide behavior: share implementations and tests too.
  BASIC wraps these C services; keep resident ABI changes separately measured.
- [ ] Define `EDIT.COM` as a standalone ASCII source editor usable for `.BAS`.
  Begin with Edit/Save/Return/Run; consider QBasic-style integration and an
  original Gorilla-style example after source preservation and app-launch
  contracts work within the transient memory limits.
- [x] Provide a bounded polling-based frame clock where verified VERA status
  permits it, with timeout/fallback. No CPU-speed-dependent delay loops as the
  finished game clock; no assumption that resident interrupts already exist.
- [x] Normalize key down/up, navigation, mouse deltas/buttons, SNES state, and
  serial character input into actions while retaining the raw public ABI.
- [x] Define initial cleanup checkpoints for success, errors, Ctrl-C, and missing
  assets. Apps release their own objects and restore display/audio before return.
- [x] Add explicit make source lists/include paths for current nested app directories. Add
  per-app source lists and asset staging, without recursive wildcard linking or
  changes to existing command names.
- [x] Choose minimal host test/build tools after checking current developer
  setup. Keep host and guest targets independent; document prerequisites.
- [x] Record current artifact sizes and hardware validation separately from emulator
  results; neither successful compilation nor emulator boot proves board timing.

The detailed plans contain further questions and proposed defaults. Resolve
those at the relevant milestone rather than blocking all work up front.
