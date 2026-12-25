# Understanding and contributing without an AI assistant

This repository, its build scripts and recorded evidence must be sufficient to
maintain the project. Chat history and access to Codex are not prerequisites.
The source defines implemented behavior; documentation explains contracts and
intent, and tests/evidence state what has actually been checked.

See [external origins and notices](../THIRD_PARTY.md) and the
[audit coverage/findings](audit/CODE_AUDIT_FINDINGS.md) for source history, confirmed
cleanup decisions, reproducible checks and work still awaiting review.

## Start here

Game contributors must also follow [GAME_DEVELOPMENT](games/GAME_DEVELOPMENT.md),
including dirty rendering and sustained-input timing checks.

1. Read [Getting started](../GETTING_STARTED.md) for tools and builds, then
   [ARCHITECTURE](ARCHITECTURE.md) for the system boundaries.
2. Read [DEVELOPMENT](DEVELOPMENT.md) before changing code. Use [ABI](ABI.md),
   [MEMORY_LAYOUT](MEMORY_LAYOUT.md) and [SDK](SDK.md) for exact interfaces,
   placement constraints and application development.
3. Use [NEXT_WORK](NEXT_WORK.md) for priorities and [WORK_STATUS](WORK_STATUS.md)
   for acceptance. Dates matter: earlier investigations can contain superseded
   failures, byte counts and hardware requests. Completed reports are evidence,
   not a cumulative test list.
4. For BASIC, use its [reference](basic/BASIC_REFERENCE.md),
   [feature matrix](basic/BASIC_COMPATIBILITY.md) and [index](basic/README.md).
   The selected integer milestone is accepted on both CPUs; the broader language
   plan is not a list of already implemented features.
5. For the emulator, read its [README](../emulator/README.md),
   [accuracy record](../emulator/docs/ACCURACY.md) and
   [pause/resume backlog](../emulator/docs/PAUSED.md). Existing guest tests are
   usable while emulator feature work is paused.

## Follow one operation through the code

| Question | Starting points |
| --- | --- |
| How does the machine boot? | `src/rom/`, `src/stage0/`, `src/sys/system_main.c`; [architecture](ARCHITECTURE.md) and [boot check](BOOT_SMOKE_TEST.md) |
| How does a command/app call the OS? | `src/sys/commands.c`, `src/sys/os_services.c`, `src/include/`; [ABI](ABI.md) and [SDK](SDK.md) |
| Where does portable logic end? | Shared `src/drivers/` and `src/apps/app_*` helpers; CPU startup, assembly and bus transport under `src/platform/` |
| How does BASIC reach graphics/audio? | `src/apps/os/basic/` parses language operations and dispatches modules; shared app-linked media helpers perform reusable behavior; [overlay guide](sdk/APP_OVERLAYS.md) explains placement/caching |
| How do input/firmware and hardware relate? | `src/firmware/`, `src/sys/sys_input.c`, shared input helpers; [wiring index](wiring/README.md) and relevant firmware README |
| How does the emulator run the same guest? | `emulator/src/core`, `machines`, `cpu`, `devices`, `frontend`; host models execute guest binaries rather than substitute host app logic |

Start from a real command or fixture, find its dispatch, follow the public
interface to its shared implementation, then inspect the CPU backend. Compare
the matching test before editing. Distinguish shared source from compiled copies
in different overlays; native games can use SDK media helpers without BASIC.

Three useful traces through the current shared code:

| Operation | Follow the implementation | Boundary to preserve |
| --- | --- | --- |
| BASIC SAVE | `src/apps/os/basic/basic_app.c` loads `app_file_overlay.c` through `app_overlay.c`; the writer uses `app_fat_file_write.c`, `app_fat_prepare.c` and the shared FAT/block drivers. `scripts/common/app_overlay_build.ps1` builds that same FWRITE module for BASIC, VI and GAMECFG. | The interpreter's bank object remains owned by BASIC; the writer streams it while its code occupies the overlay window. Keep caller data outside that window and preserve commit/error cleanup. |
| COPY/MOVE | `src/apps/os/copy.c` / `move.c` implement command policy; `app_fat_copy.c` uses resident file reads and app-local FAT mutation drivers. `app_fat_prepare.c` supplies the common mount sequence. | MOVE deletes the source after successful copying; overwrite/cancellation boundaries belong to the command contract. A shared helper must not merge independent FAT state or reorder transactions. |
| MOD playback | `src/apps/utils/modplay.c` coordinates loading/playback; `app_mod.c` / `app_mod_fx.c` handle tracker semantics; shared resource, PCM and mixer modules handle banked samples, mixing and VERA output. | Native mixer kernels sit behind the shared C interface. Keep bank ownership, FIFO deadlines and cleanup distinct from optional UI work. See MODPLAY's optimization reports for measured tradeoffs. |

The two implementations of a CPU backend are intentional. Separate optional
link units are intentional too: LABEL links plain decimal output, while DIR
also links field padding. Source reuse should not force unrelated code into a
small executable. Read the app source lists in `makefile` and overlay build
recipes to determine what is actually linked; a nearby file is not necessarily
a live dependency.

## Reproduce and assess a change

Build from the root using the documented tool versions. `make 6502`, `make z80`
and `make help` are the main entry points; use the focused test target appropriate
to the area. `make test` is a broader regression entry point. Test scripts under
`scripts/` and `tests/` contain the exact compiler, fixture and emulator commands.
Generated binaries, maps, logs, SD trees and images live under ignored `output/`. The [output layout guide](BUILD_OUTPUT.md) distinguishes deployment folders, logs, fixtures and experiments; `make organize_output` groups historical clutter.
Reports may reference local logs that are not committed: use their reproduction
commands and committed CSV/hash evidence, and state when a frozen historical
artifact is unavailable rather than pretending to reproduce its exact bytes.

Build/unit success, emulator guest success and physical acceptance are different
claims. Hardware checks should cover only changed behavior on affected CPU
ports; keep instructions short and supply `.BAS`/native fixtures where practical.
Record which board, binaries, scenario and result were checked. No unrelated
hardware retest is needed for documentation alone.

Use Git to recover decisions and scope:

```text
git log --oneline -- docs/NEXT_WORK.md
git log -p -- src/apps/common/app_vera_audio.c
git blame src/apps/common/app_vera_audio.c
git show 282af2a
```

The final command is an example graphics milestone. A commit's code/tests show
what changed; its report describes scope and evidence. Historical commit evidence
does not automatically establish acceptance for later changes.

## Leave the next maintainer a usable handoff

Each bounded change should explain its problem, public behavior, ownership and
cleanup, important constraints/tradeoffs, relevant paths, validation commands and
results, and remaining limitations. Put API contracts beside the declarations,
explain non-obvious hardware/compiler workarounds where they occur, and link
larger decisions from the architecture/SDK rather than relying on chat.

Keep one clear current status and backlog; move completed investigation reports
and their evidence together into `completed` and update links. A new contributor
should be able to locate a feature, build it, run a relevant test, understand why
its constraints exist and identify the next unresolved task. If that requires
asking the original author or assistant, record the missing explanation as a
documentation defect and fix it with the relevant work.

Current native game: [BRICK RUN](games/BRICKRUN.md) documents model/render/controller boundaries, editable embedded assets, exact test commands and scoped acceptance/pacing limits.

Current handoff: [PSG_EFFECTS](completed/PSG_EFFECTS.md) records the shared core, BASIC/native consumers and their validation/acceptance. [MOD_ASSESSMENT](completed/audio/MOD_ASSESSMENT.md) records
read-only corpus findings, not a working player. [CODE_AUDIT](audit/CODE_AUDIT.md)
defines the requested whole-repository reuse and language/framework review.

The working player is documented in [MODPLAY](audio/MODPLAY.md); the assessment above
is its earlier feasibility record. The current pending hardware handoff is
[the attribution/reuse audit](completed/audit/CODE_AUDIT_HARDWARE.md). Its manifest identifies
the final ROMs and staged SD files; old reports do not add tests to that handoff.
