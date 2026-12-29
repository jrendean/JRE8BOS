# Completed Milestones

Reviewed 2026-12-06 against project records, source, and user hardware reports.
This is an index of accepted milestones. The active backlog and remaining
validation work stay in [NEXT_WORK.md](NEXT_WORK.md) and [WORK_STATUS.md](WORK_STATUS.md).

## Implemented Baseline

- [x] Selected capacity/provenance/licensing/serial-upload sequence completed,
  2026-12-24: measured recovery and duplication review, current-source provenance
  closure, GPLv3-only root/subfolder notices and the 0..65535-byte PC-to-SD uploader.
  Software and scoped both-board functional checks pass. The subsequent
  [Z80 stability follow-up](hardware/Z80_CONSOLE_STABILITY_20261224.md) is resolved
  for now by owner acceptance after successful automated and keyboard-only checks;
  cause unknown, with no production fix claimed. Both CPU ROMs and the replacement font have since passed [physical review](WORK_STATUS.md#physical-rom-and-basic-confirmation).

- [x] Application sources and repository scripts organized by purpose, including
  source/SD DIAG placement and updated imports, Make/CI/editor/package paths.
  [Script layout and final validation](tools/SCRIPT_LAYOUT_20261224.md).

- [x] EDIT dialog redraw and persistent system-wide wheel direction accepted
  on both boards, 2026-12-24: changed-file CRCs, clipped serial output and user
  speed/inversion/reboot-persistence feedback pass. [Redraw evidence](completed/apps/EDIT_DIALOG_PERF_20261224.md)
  and [physical observations](completed/apps/APP_WORK_FOLLOWUP_PHYSICAL_20261224.md). The separately
  found [nonroot filename correction](completed/apps/EDITOR_CWD_PATHS_20261224.md) also passes all
  six changed-file CRCs and EDIT/VI load/save checks on both boards. Settings and
  original files are retained; scratch files removed; root prompts restored.

- [x] Application source/DIAG layout, cancellable filesystem commands and
  format-16 DOS EDIT/keyboard-only VI accepted on both boards, 2026-12-24.
  [CRC, serial and user mouse/display evidence](completed/apps/APP_WORK_PHYSICAL_20261224.md).
  Follow-up dialog performance and global wheel preferences remain active.

- [x] Current 6502/Z80 VGA emulator phase accepted as good enough by user
  direction, 2026-12-23. Final MSVC 29/29 and GCC/Clang 31/31 suites,
  installed-board comparisons and extracted package checks pass.
  [Acceptance and evidence](../emulator/docs/WORK_STATUS.md). The documented
  Z80 VERA read limitation, additional video modes and electrical/analog
  fidelity are retained boundaries, not blockers to this phase. New hardware,
  systems and platforms must include emulator parity or an explicit follow-up.

- [x] Provenance investigation and maintenance reconciliation, 2026-12-11:
  [archived evidence](completed/audit/PROVENANCE_REVIEW.md) and offline integrity
  verifier pass. Missing permissions/import records remain explicit external
  facts; executable instructions/data and deployment files are unchanged.

- [x] BRICKRUN bounded phase profiling and equivalent-output rendering/compiler
  optimization pass validated in both native guests, 2026-12-07;
  [measurements, hashes and limits](completed/games/BRICKRUN_PACING.md).
  No new hardware check for this batch; strict wall-clock pacing and game-release
  acceptance remain open.

- [x] Shared EDIT/VI/MODPLAY file picker and file-open redraw correction accepted by user report, 2026-12-06; [archived scope, memory costs and hashes](completed/sdk/FILE_PICKER.md). Compiler/native evidence covers both CPUs; final hardware confirmation did not restate CPU coverage.

- [x] Shared serial Escape lookahead accepted on both boards, 2026-12-06: standalone VI/EDIT Escape, arrows, typing and shell recovery; [archived scope, costs and hashes](completed/sdk/SERIAL_ESCAPE.md).

- [x] DOS-style EDIT, basic mouse interaction and shared VI relocation/file transitions accepted by user report, 2026-12-06; [archived scope, validation and hashes](completed/apps/EDITOR_GUI.md).

- [x] Generic game-defined settings, migration, distinct consumers and corrected GAMECFG install accepted on both systems, 2026-12-06; [archived schema evidence](completed/games/GAME_SETTINGS_SCHEMA.md).

- [x] MODPLAY pause/resume, prepared-song restart, master volume, cached defaults and stop accepted on both boards, 2026-12-06; [archived controls evidence](completed/audio/MODPLAY_CONTROLS.md).

- [x] Latest BASIC CRC/engine-prefix performance batch accepted on both boards, 2026-12-06 (`f3c139d`); [archived evidence](basic/completed/TRANSFER_BATCH.md).
- [x] BENCH checked 32-bit totals and block-range preflight pass both compiler and native guest checks; [contract](performance/BENCH.md). No new hardware check required.

- [x] Repository-wide source/reuse/attribution/readability and technology review
  completed, 2026-12-05, with explicit per-file review levels, fixes and retained
  exceptions. [Final automatic evidence and costs](audit/CODE_AUDIT_FINAL.md).
  Physical acceptance of the final ROM/SD batch (`807f773`) passed on both systems by user report, 2026-12-06. The scoped hardware handoff is closed.

- [x] Selected integer BASIC milestone accepted on both CPUs (2026-12-02): math/random, read channels, graphical text/scrolling, four sprite images and audible cleanup. See the [completed checklist](basic/completed/BASIC_RELEASE_CHECKLIST.md). Shared timed PSG core, BASIC/native consumers and all four focused physical checks are also accepted on both CPUs (2026-12-03); see [the effect report](completed/PSG_EFFECTS.md).

- [x] 2026-11-28 mouse/wheel regression resolved and accepted on both Z80 and
  6502 after flashing the main `input_adapter_attiny861a.hex`. Corrected PS/2
  low-phase command transmission and ACK-to-response handoff; hardware evidence
  includes ID 03, FA reply, no startup error, both scroll directions, movement
  and left/right/middle press/release. Wheel negotiation is now the default.
  Signal tests reject the old transmitter and cover both device ports; see
  [firmware notes](../src/firmware/Input/README.md).

- [x] Common SD-loaded stage zero, ROM reclaim, sector-list handoff, and resident
  boot on 65C02 and Z80, validated on hardware.
- [x] Memory-map/size validation and documented boot smoke procedure.
- [x] First FAT memory-recovery pass: ROM-only lookup linkage and shared mount/copy
  scratch recover 726/649 resident bytes on 6502/Z80 and 512 bytes of COPY/MOVE
  BSS each. Host suites pass; user reports shorter smoke tests work on both CPUs.
  Full manual/fault coverage is not implied. See [MEMORY_REVIEW.md](completed/performance/MEMORY_REVIEW.md).
- [x] Data banking, ownership/catalog APIs, `BANK.COM`, and file-to-bank loading
  on Z80 and manufactured-PCB 6502, validated on hardware. Banked executable
  app-private overlays and bounded object writes are also implemented under ABI
  0x002E and exercised by BASIC/VI; arbitrary relocatable executable banking is
  still a separate future feature.
- [x] MCP7940N RTC, buffered I2C, `DATE.COM`, and `UTILS/I2C` diagnostics,
  validated on hardware.
  The 2026-11-28 Z80 detection report is now resolved per user testing; a swap
  between PB1 SDA-drive and PC2 SDA-sense wires is suspected. RTC currently
  connects only to Z80. No RTC software change was needed; fresh retention/
  timestamp checks are not implied by the detection recovery.
- [x] Centralized RTC-backed FAT timestamps with deterministic 1980 fallback.
- [x] FAT 8.3 path traversal and app-local mutation commands, including directory
  creation/removal, copy/move/delete, attributes, and volume label management.
- [x] Metadata reporting through `LABEL /v`, timestamped `DIR` output, and media
  refresh support. Long filenames and generic random-write APIs remain deferred.
- [x] Shell line editing and four-entry session recall, using UART and adapter
  navigation input.
- [x] Uniform ATtiny keyboard/mouse/four-SNES transport and resident adapter-event
  ABI; direct CPU PS/2 and direct `SNES.COM` polling retired. Hardware transport
  validation on both hosts is recorded in the roadmap. ABI `0x002D` adds app
  UART events; current ABI is 0x002E. Shared retained input/actions now serve GAME
  and BASIC, with source-side motion retention and receive-integrity recovery.
- [x] App-linked banked-resource, VERA bitmap/sprite, and SNES helpers plus
  `GAMES/GAME` demo. Common mouse/key/SNES actions and bounded timing/session/PSG
  services are implemented; the complete game and final assets remain open.
- [x] First [cooperative Ctrl-C milestone](completed/CTRL_C_PLAN.md), accepted after
  hardware testing of input, benchmarks and GAME. ABI `0x002D` merges serial
  and adapter events; apps opt in through shared helpers and cleanup checkpoints.
  COPY/MOVE file-boundary cancellation is now implemented with both compiler
  suites passing and user hardware confirmation on both CPUs. Exhaustive stress/latency cases
  remain follow-up coverage. No asynchronous termination or FAT rollback.
- [x] Ctrl-C output/graphics follow-up accepted on both physical CPUs,
  2026-11-28: serial and PS2 INPUT ABORT, TYPE, HEXDUMP, bitmap bars/checker,
  tile scroll and sprite bounce, with shell/display recovery and a fresh
  SD-reading launch. Automated production-entry tests pass on both compilers.
  Exact latency and adverse-I/O stress remain optional follow-ups.
- [x] GAME bitmap/sprite/input demo and optional `/verify`, accepted on both CPUs.
  Includes console recovery, 6502 VERA store hardening, explicit-address reads,
  and the Z80 field-bit comparison workaround. The underlying Z80 read-increment
  cause and earlier 6502 banked-loader stall remain separate investigations.
- [x] CPU-specific VERA SD payload loops behind portable C interfaces. Both current boards exercise the fast paths in accepted file/BASIC/MOD workflows. Dedicated electrical/worst-case timing studies are not claimed; use each bounded report for its exact scope.

## Recent software and assessment milestones

- [x] BASIC input recovery accepted on both CPUs, 2026-11-29: host-edge IRQ
  servicing, motion retention and PS/2 integrity/recovery fixes remove the
  reported freezes/false wheel data. Core BASIC input/frame/bitmap/PSG bindings
  and the then-current format-12 caches were delivered (superseded by accepted format 17); broader BASIC and performance
  work remain open. See [WORK_STATUS.md](WORK_STATUS.md).
- [x] Initial VI.COM scope accepted, 2026-11-29: edit/save/run and typing
  improvement reported working. Both-CPU guest and memory checks pass; the
  user's physical CPU was unspecified. Undo/search/EDIT remain separate work.
- [x] In-system programming assessment and ATtiny requirements documented:
  retain existing CPLD JTAG header and external GAL programming. ATtiny
  hardware/app implementation is deferred, not completed.

## Planning Completed; Runtime Work Still Open

- [x] [BASIC plan](basic/BASIC_PLAN.md), [game plan](games/GAME_PLAN.md),
  [emulator plan](EMULATOR_PLAN.md), and [delivery layout](SOFTWARE_DELIVERY_PLAN.md).
- [x] [Interrupt design](hardware/INTERRUPT_ARCHITECTURE.md) exists; resident interrupt
  support remains unimplemented.

## Document Lifecycle

Keep current references (architecture, ABI, SDK, memory maps, and operational
hardware notes) at stable paths. Mark finished milestones here and update the
relevant plan's status when its acceptance criteria pass. A document with open
follow-up tasks remains useful even after its first milestone is done.

Per the user's 2026-11-28 direction, wholly completed plans may move into
[`docs/completed/`](completed/README.md). Update inbound and relative links when
moving them. Plans with open acceptance or implementation tasks stay active;
completion of planning alone does not mean the planned software is complete.
Current API/architecture references retain stable paths. The existing
[wiring history index](wiring/complete/README.md) also includes historical and
operational notes; its name does not establish that VERA follow-ups are done.
