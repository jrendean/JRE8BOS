# Completed Milestones

Reviewed 2026-11-15 against project records, source, and user hardware reports.
This is an index of accepted milestones. The active backlog and remaining
validation work stay in [ROADMAP.md](ROADMAP.md).

## Implemented Baseline

- [x] Common SD-loaded stage zero, ROM reclaim, sector-list handoff, and resident
  boot on 65C02 and Z80, validated on hardware.
- [x] Memory-map/size validation and documented boot smoke procedure.
- [x] First FAT memory-recovery pass: ROM-only lookup linkage and shared mount/copy
  scratch recover 726/649 resident bytes on 6502/Z80 and 512 bytes of COPY/MOVE
  BSS each. Host suites pass; user reports shorter smoke tests work on both CPUs.
  Full manual/fault coverage is not implied. See [MEMORY_REVIEW.md](MEMORY_REVIEW.md).
- [x] Data banking, ownership/catalog APIs, `BANK.COM`, and file-to-bank loading
  on Z80 and manufactured-PCB 6502, validated on hardware. Banked executable
  overlays and a general mutable-object write API remain separate work.
- [x] MCP7940N RTC, buffered I2C, `DATE.COM`, and `UTILS/I2C` diagnostics,
  validated on hardware.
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
  UART events; shared game-action policy remains open.
- [x] App-linked banked-resource, VERA bitmap/sprite, and SNES helpers plus
  `GAMES/GAME` demo. Full games, final assets, and common mouse/key action mapping
  remain open.
- [x] First [cooperative Ctrl-C milestone](CTRL_C_PLAN.md), accepted after
  hardware testing of input, benchmarks and GAME. ABI `0x002D` merges serial
  and adapter events; apps opt in through shared helpers and cleanup checkpoints.
  COPY/MOVE file-boundary cancellation is now implemented with both compiler
  suites passing and user hardware confirmation on both CPUs. Exhaustive stress/latency cases
  remain follow-up coverage. No asynchronous termination or FAT rollback.
- [x] GAME bitmap/sprite/input demo and optional `/verify`, accepted on both CPUs.
  Includes console recovery, 6502 VERA store hardening, explicit-address reads,
  and the Z80 field-bit comparison workaround. The underlying Z80 read-increment
  cause and earlier 6502 banked-loader stall remain separate investigations.
- [x] CPU-specific VERA SD payload loops behind portable C interfaces. Z80
  performance/correctness validated; 6502 hardware timing/correctness remains open.

## Planning Completed; Runtime Work Still Open

- [x] [BASIC plan](BASIC_PLAN.md), [game plan](GAME_PLAN.md),
  [emulator plan](EMULATOR_PLAN.md), and [delivery layout](SOFTWARE_DELIVERY_PLAN.md).
- [x] [Interrupt design](INTERRUPT_ARCHITECTURE.md) exists; resident interrupt
  support remains unimplemented.

## Document Lifecycle

Keep current references (architecture, ABI, SDK, memory maps, and operational
hardware notes) at stable paths. Mark finished milestones here and update the
relevant plan's status when its acceptance criteria pass. A document with open
follow-up tasks remains useful even after its first milestone is done.

A general `docs/Completed/` folder is unnecessary now. Use an archive only for
superseded historical documents, with a status/replacement link and updated
inbound links when moved. The existing [completed wiring index](wiring/complete/README.md)
continues to organize hardware history; its presence does not mean every VERA
feature, including analog audio, has been validated.
