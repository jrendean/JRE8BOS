# Development Notes For JRE8BOS

These are project-specific working conventions for everyone contributing to JRE8BOS.
They capture decisions made during hardware bring-up and FAT/system-size work.

## Core Direction

- Keep one planning owner per question: NEXT_WORK is the ordered project backlog;
  WORK_STATUS is the accepted baseline and pending checks; ROADMAP is long-term
  direction. Domain guides/reports own contracts, measurements and hashes. Link
  evidence rather than copying progress logs into each page. Archive superseded
  status snapshots; completed work must not remain an unchecked active task.

- Keep documentation organized by subject using [the documentation index](README.md).
  Keep only shared project references and navigation at the docs root. Archive
  accepted, bounded investigations under `completed/` with their CSV evidence;
  leave unfinished work active. Update relative links, source/tool references
  and report destinations when moving documents. Historical checklists retain
  their acceptance scope and do not become requirements for later changes.

- Games must follow [GAME_DEVELOPMENT.md](games/GAME_DEVELOPMENT.md): affected-area
  redraws, bounded input, sustained-input timing checks, visible settings,
  nonblocking audio and complete resource restoration apply from the first build.
- User direction (2026-12-24): always redraw only what needs to change, across
  all applications and dialogs. Update changed cells/regions and the old/new
  selection instead of rebuilding an unchanged screen, frame, labels or buttons.
  File-list scrolling/paging must preserve dialog chrome. Use a full repaint
  only when opening/replacing the whole view or recovering invalid display
  state; verify redraw costs with affected-region and output/timing checks.

- Before implementation, search for existing OS/SDK/platform/build/test helpers.
  Reuse or extend them when contracts agree. Put genuinely shared behavior in
  one maintained implementation with thin consumer/CPU adapters; document
  intentional separation and measure costs on constrained targets. Do not merge
  independent test oracles into the implementation they validate. The full
  [code/reuse and technology audit](audit/CODE_AUDIT.md) has a separate coverage and
  findings ledger; ordinary review remains ongoing after that audit closes.
- Make every change understandable without an AI assistant: keep contracts,
  ownership/cleanup, rationale, reproduction commands, evidence and limitations
  in the repository. Use the [human contributor guide](CONTRIBUTOR_GUIDE.md).
  Chat history must not be the only source of a required explanation.
- Attribute copied, adapted or externally inspired work in source comments or
  nearby documentation, preserving applicable license/notice requirements.
  Explain algorithms, invariants and unusual hardware/optimization choices for
  human readers; avoid line-by-line narration and invented origins.
  For every new external source, record the author, upstream URL, pinned
  revision, affected local files, changes and applicable license/notice in the
  same change. Preserve required notices and distinguish behavioral references
  from imports. Update THIRD_PARTY.md and provenance checks when appropriate;
  state missing facts explicitly rather than assigning inferred terms. The
  [completed provenance follow-up](completed/audit/PROVENANCE_REVIEW.md) records
  the established evidence and outstanding external facts.
- Treat cleanup as part of normal changes: inspect touched code and its callers
  for stale/dead implementations, redundant logic/state, unsafe bounds and error
  handling, hidden ownership assumptions, and unnecessary work or allocation.
  Fix confirmed issues within scope; record broader findings in CODE_AUDIT.
  Check build/test references before removing a file, and preserve generated
  inputs, vendor notices, independent test oracles and deliberate CPU differences.
- Sharing must earn its cost on constrained targets. Measure linked code/data,
  stack/bank effects and relevant timing on each affected CPU; a shorter source
  file is not proof of smaller or faster output. Rework or document regressions
  rather than presenting them as optimizations. Keep global compiler/ABI changes
  separate until representative consumers demonstrate a benefit.
- Build before/after measurements from identified source revisions with the
  same toolchain and flags. Existing output files may be stale; never attribute
  their size/timing differences to a refactor without a fresh baseline. Keep
  optional code in separate link units when that avoids unused dependencies,
  and inspect generated code before blaming or changing optimization flags.
- Validate the changed behavior with focused automatic checks. State the exact
  scope of remaining hardware work and keep manual input/output short; do not
  reopen unrelated accepted suites or claim the whole audit complete from a scan.
- User direction (2026-12-23): run only targeted and/or relevant tests for each
  change. Do not run all tests after every edit or completed step. Once all
  planned work is finished, run the entire test suite as the final acceptance
  gate. Reuse passing results during implementation unless a relevant change
  or failure requires another run; documentation-only notes do not restart tests.
- Budget validation as part of the change: choose the smallest fixtures covering
  its consumers and failure boundaries, run independent checks together where
  practical, and keep full logs under `output/logs` while reporting short results.
  Reuse passing evidence for unchanged source/artifacts. Repeat or broaden only
  after a relevant edit, failure or unresolved concern. Long language releases,
  song corpora and stress/profile runs are explicit gates, not a default loop.
  Prefer executable `.BAS` checks and a few short commands on physical boards;
  keep each hardware handoff specific to the changed behavior and binary hashes.
- Parallelize independent guest CPU/case groups when their executables, host
  objects, SD images and result files are isolated. Keep compiler groups that
  can leave temporary files beside sources sequential, and finish guest linkers
  before rebuilding their shared emulator library. Freeze production app files
  during guest runs and verify their hashes afterward. Emulated-cycle gates
  retain their meaning under host scheduling; measure wall-clock benchmarks
  separately from concurrent test workloads.

- Every BASIC feature, keyword, syntax or semantic change must update
  `docs/basic/BASIC_REFERENCE.md`, `docs/basic/BASIC_COMPATIBILITY.md` and relevant examples
  in the same change. Include contexts, arguments/ranges/units, side effects,
  errors and limits; distinguish planned features from working guest support.
- BASIC now uses a fixed frontend and app-local engine/FAT-writer overlays.
  Keep source in bank objects and variables/transfer buffers below `$4000`;
  switch code only after
  the engine returns. Deploy BASIC.COM/BASIC.OVL/BASICCTL.OVL/BASICDEV.OVL/
  BASICIO.OVL/BASICSTR.OVL/BASICMEM.OVL/BASICFIL.OVL/BASICEXT.OVL/BASICRTC.OVL/BASICNUM.OVL/FWRITE.OVL together (BASIC private format 29; shared FWRITE format 12); preserve
  the per-region build/CRC checks and 512-byte stack gate. See APP_OVERLAYS.md.
  The format-24 engine cache may retain only proven immutable CODE/RODATA.
  Keep mutable initialized DATA in its checked first-page prefix; account for
  every replacing module's payload and BSS, and fully invalidate unpinned writes.
  Changes to linker layout, writable code or compiler/runtime sections must update
  these gates and the independent overwrite/readonly-write fixtures together.

- Performance, memory reduction and code-sprawl review are ongoing alongside
  feature delivery. BASIC is still reported slow. Measure cold/warm SD/module
  work, parsing/copies, binary/BSS/stack/bank use and latency before/after a
  bounded change on both CPUs. Keep hardware timing distinct from emulated
  cycle totals; see NEXT_WORK.md. A passing size gate is not an optimization result.
  Plan dedicated optimization reviews too, before memory/deadline failures force
  them. Cover the feature and its shared backing services, inspect generated code
  where profiles point, record rejected tradeoffs, and reserve measured CPU time
  for future consumers such as game music. See MODPLAY_OPTIMIZATION.md.

- For physical card updates, always stage the changed files directly in
  `output/sd/6502` and/or `output/sd/z80` for the affected CPUs. Verify the
  staged copies and tell the owner which relative paths to copy. Do not create
  ZIP files or separate handoff folders for card updates.
- Any update to `output/sd/<cpu>` must also refresh its managed emulator image
  `output/emulator/images/<cpu>/sdcard.img` using `scripts/build/update_emulator_sd.ps1`.
  Normal staging and the PowerShell emulator launcher do this automatically;
  invoke the updater after manual/scripted staging changes too. Preserve the
  previous image if generation or replacement fails; do not stop user sessions.

- Guest install tests must use the shipping app directories and bare-name search
  path. Do not mask stale staging by overwriting a higher-priority root/OS copy
  of a utility shipped in UTILS. Reuse staging helpers for paired files and legacy
  alias cleanup; document physical-card removals because copy-only upgrades do
  not propagate deletions. Test cached launches as well as qualified paths.

- Emulator feature work resumed by explicit user instruction, 2026-12-11, for
  the existing 6502/Z80 systems. Follow `emulator/docs/WORK_STATUS.md` and the
  accuracy record; the historical pause is superseded. New processors/platforms
  remain outside this batch. Keep real guest I/O and one shared C device core.

- The LCD controller is HD44780 (user-confirmed). Render character dot matrices
  and CGRAM on an LCD surface; keep surrounding information on the native panel
  background. The guest currently uses 20x4 addressing; confirm the physical
  module's geometry and CGROM variant before claiming an exact visual match.

- Both current CPU boards run at 10 MHz (user-confirmed). Default emulator
  profiles to 10 MHz and keep clock, ROM/SD/stage paths and desktop preferences
  separate per CPU. CPU changes restart the emulated system; serial is optional.
- Revisit [SIEVE](performance/SIEVE.md) on each new CPU/board, crystal change, or emulator
  CPU/bus/wait-state/timer change. Compare matching compiler profiles and binary
  identities; retain prior results rather than replacing them. Physical checks
  stay one command per affected board. Passing this workload is not full CPU
  conformance and is not permission to tune a model to one benchmark.
- Desktop defaults: VERA requests 2x framebuffer size, panel to its right,
  optional half-height serial below the pair. Fit the layout to the work area.
  Keep information collapsible per CPU and native control backgrounds consistent.
- The current physical systems have no interrupts wired (user-confirmed).
  Keep CPU IRQ inputs disconnected in shipped emulator profiles. Devices still
  update pollable status flags such as VERA VSYNC; CPU interrupt routing belongs
  only in explicitly connected test fixtures or a future documented hardware revision.

- Bare shell commands may reuse the loaded COM image. Mutable initialized DATA
  is not restored on that path: explicitly reset per-run state or place ordinary
  zero-initialized state in BSS, which startup clears each launch. Low-RAM loader
  state still follows its placement contract and must reset at its entry points.
  Include consecutive bare-name launches without another COM between them;
  qualified paths and BANK diagnostics can force reloads and hide cached-launch
  bugs. Test the command spelling that users actually run.
- Keep 6502 and Z80 behavior aligned at the OS and app level. Platform-specific
  code is fine for startup, linker maps, CPU trampolines, and hardware access,
  but avoid separate user-visible features or divergent command semantics.
- Portability is the default contract, not a prohibition on assembly. Use
  CPU-specific assembly for measured hot paths when it stays behind the same
  driver, platform, or OS ABI surface as the portable C implementation.
- C remains the default. Assembly is appropriate only where it has a clear
  measured performance or size benefit, such as a tight transfer loop or 16/32-bit
  arithmetic that compilers expand poorly. Always implement and measure the C
  version first. Before recommending, introducing, or replacing code with
  assembly, explain the measured reason and ask the user for approval.
- User direction (2026-12-24): measured native assembly for performance or memory
  savings is approved within the selected capacity/duplication pass (NEXT_WORK
  item 9). Further per-routine approval is not required for that scope. Still
  record the portable C baseline, linked code/data/stack costs, affected timing,
  public C boundary, provenance and regression evidence; retain portable
  reference behavior and reject unmeasured/regressing substitutions.
- User direction (2026-11-29): investigate small per-CPU optimizations as needed,
  retaining one portable C BASIC implementation rather than assembly rewrites
  for every supported CPU. Prioritize measured shared OS/platform hot paths;
  an app-linked backend can use the same approach where its work is app-local.
  Preserve public C interfaces, behavioral parity and a portable fallback.
- Every public OS, app, and driver API remains C: C declarations, C data
  structures, and C-visible return/status values. Platform assembly is private
  behind that interface and must never require an app or shared caller to know
  CPU register conventions, assembly symbols, or mapper details.
- Shared peripherals have one shared behavioral implementation. Keep register
  policy, initialization sequences, bit preservation, and device protocols in
  common driver/app code; platform branches should contain only the minimum bus
  transport needed for MMIO versus port I/O, plus measured bulk-transfer fast
  paths. This applies to the 16550, 8255, VERA, HD44780, input adapter, and later
  shared devices.
- Treat PCB constraints as real constraints. Do not assume GAL pins, address
  lines, or memory-mapped I/O can move freely unless the user explicitly says the
  hardware can change.
- Review generated instructions for side-effecting MMIO, not just C `volatile`
  semantics. The 6502 app VERA/block backends deliberately retain runtime-valued
  volatile base addresses to match the resident unindexed store form. Do not
  fold them back into indexed absolute stores without reviewing bus behavior
  and running the code-generation checks in `make test_control`. CPU dummy-read
  behavior differs by variant; see
  [the VERA investigation](completed/hardware/VERA_6502_MMIO_INVESTIGATION.md) before claiming a cause.
- Prefer conservative, testable steps. Build both targets after shared changes,
  and expect hardware validation to be the final truth.
- Keep VERA's field-bit mask directly in the register comparison. The current
  Z80 optimizer discarded the store for a conditional `actual &= 0x7F`;
  `make test_control` reproduces that failure and guards the mask-table workaround.
  DATA0 reads in app graphics helpers explicitly set each byte address because
  the physical Z80 read path did not advance its counter. Keep those fixes while
  investigating the bus cause; the demo and verification are hardware-accepted.

## Memory And Size

- After the accepted Ctrl-C milestone, memory recovery is the next priority.
  See [MEMORY_REVIEW.md](completed/performance/MEMORY_REVIEW.md) for the measured module/buffer baseline.
  Preserve the 512-byte app stack gate and record actual savings on both CPUs.
- The first pass leaves 734 bytes of 6502 resident reserve. After file-boundary
  Ctrl-C and iterator fixes, COPY/MOVE have 1,601/1,567 bytes before the stack
  boundary (1,820/1,785 immediately after memory recovery). The user reports shorter hardware
  smoke checks work on both CPUs. Keep that reserve while sizing the next changes.
  `fat_legacy_lookup.c` is ROM-linked only; normal FAT paths
  must not accidentally pull the old scan loops back into resident/apps.
- The first ABI `0x002E` banked BASIC checkpoint used 415 bytes of that reserve:
  its historical 6502 SYSTEM.BIN was 31,681 bytes, leaving 319; Z80 was 26,369.
  Regenerate current size reports instead of treating these counts as current.
  Keep the bounded object-write API, strict buffer/range checks, matching format-14
  overlay package and 512-byte stack gate together. The 6502 bank helper must
  patch the STA destination, not its preceding LDA source. Guest cross-bank
  readback guards this correctness fix. Current BASIC/VI hardware reports accept
  their exercised workflows; full physical stress coverage remains separate.
- BASIC FOR/NEXT and GOSUB/RETURN keep eight loop frames and eight call frames
  in fixed state, using logical source offsets/columns. Preserve same-line
  continuation, checked NEXT arithmetic, zero-trip lexical skipping and RETURN
  cleanup of callee loops. The private context must match the engine;
  these language features add no resident vectors or code.
- Yield before switching: BASICIO handles FOR setup/DIM/LED/INPUT/READ/RESTORE; BASICSTR
  handles PRINT, assignments, numeric-function preparation and direct file commands. Always
  restore BASIC.OVL and call resume, even on I/O errors, so pending RUN state
  closes correctly. Each active module must rebind all storage callbacks; engine
  callback code is overwritten. Keep statement text, next-line offset, control
  stacks and DATA cursor fixed. Reset DATA only at the documented boundaries.
- Arrays use a lazy 32 KiB object, separate scalar names and inclusive zero-based
  bounds. Preserve target-index snapshots for INPUT/READ and lifecycle/failure
  rules in BASIC_REFERENCE.md. Source remains ASCII; SAVE excludes live values.
- Strings A$..Z$ use one lazy bank object, 255-byte values and two slots per
  variable. Evaluate into transient BASICSTR workspace, write the inactive slot,
  then commit the selector. Preserve prior values on error; clear on RUN/NEW/
  successful LOAD/exit. Scalar numeric assignment stays in the engine; other
  assignments yield. Deploy the complete matching format-14 package.
  Keep string bounds checks as bounded sums (`used + count > 255U`); the Z80
  optimizer emitted an incorrect literal comparison for `count > 255 - used`.
  Actual guest acceptance must check the 255-to-256-byte transition.
  String INPUT shares that transient buffer and commit routine; preserve raw
  line bytes, 255-byte retry behavior, editing, CRLF handling and old values
  on cancellation/failure. Numeric input retains its 79-byte limit.
  Keep LEFT$/RIGHT$/MID$ evaluation within BASICSTR: validate arguments and
  copy only the selected window, preserving depth and 255-byte intermediate
  limits. Validate wide offsets/counts before byte comparisons in the slice
  helper: the Z80 optimizer emitted a bad word comparison after subtraction.
  LEN/ASC/VAL work throughout numeric expressions through fixed-statement
  preparation; CHR$/STR$ return bytes/text in the string module.
  Preserve inline marker/result/depth-budget bytes and equal-width padding.
  Never write transient numeric atoms into banked source or SAVE output.
  Resume a prepared statement without advancing its cursor; FOR zero-trip
  requests scan only after engine restoration. LOAD filenames are consumed
  before engine source validation reuses fixed text. LIST stays in the engine.
  BASIC speed remains a user-reported issue. Caches are implemented; reprofile
  the current cold/warm paths rather than assuming the old SD-dominated split
  still applies. Track ongoing memory/code-size work explicitly in NEXT_WORK.md.
- Headless acceptance is already unthrottled at simulated 10 MHz. Prefer quick
  smoke/focused suites during development and explicit full/fault regression
  before delivery. Preserve UART/device timing and all overlay integrity checks;
  see tests/basic/README.md for benchmark and timing commands.
- COPY/MOVE poll only outside complete file operations. Never insert a poll
  between overwrite deletion and retry or between MOVE copy and source deletion.
  Wildcard batches use already-resolved destination filenames: another dir_open
  invalidates the resident source cursor even when it fails. Keep the real-command
  ordering/cursor regressions in `make test_control`.
- `fat_copy.c` reuses mount scratch (`boot_sector`) only between mounts. Keep
  `fat_buffer` separate while transfer data is live; cluster allocation uses it.
  Preserve an I/O failure before cleanup calls, which overwrite fat_work_status.
  Run `make test_fat` after touching these lifetimes, lookup linkage or copy cleanup.

- `SYSTEM.BIN` is precious. Avoid adding resident OS vectors or shared resident
  helpers unless several commands/apps need them or the resident system itself
  needs them.
- Prefer moving narrow features to `.COM` apps over growing the resident system.
  LCD, LED, debug/dump, raw block diagnostics, and raw bank diagnostics remain
  app-local. FAT mutation paths, including `TOUCH.COM` and `ECHO.COM`, are now
  app-linked; measure size before proposing any move back into the resident OS.
- Keep richer VERA graphics/sprite/sound demos app-local in `VERA.COM` or
  dedicated demo apps unless several apps or the console path need the same
  helper resident.
- Text-mode apps use OS console calls. Graphics apps and BASIC bindings use
  shared app-linked VERA/input services with hardware transport underneath.
  Shell output mirrors to serial/VERA by default; a graphical UI need not have
  a serial equivalent. Plan serial-only diagnostics that cannot corrupt the
  active VERA scene, and restore shell display policy on exit. Do not make apps
  access UART registers to work around missing app-visible serial input.
- The shell editor uses a static VERA underline in private sprite slot 1, with
  image data at `0x1C020`. It overlays the character under the edit point; do
  not expose or reuse that cursor state as an app API.
- `UTILS\VERA cursor` is the hardware test surface for future cursor work:
  `line` and `box` use a dedicated sprite, while `attr` changes only a text
  cell's color and `read` reports its character/color bytes.
- Treat generic `VERA.COM load` as a diagnostic/convenience path. The supported
  resource pipeline is `BANK LOAD <file>` followed by `VERA RESOURCE UPLOAD <id>
  <vram-address>` and, when finished, `VERA RESOURCE RELEASE <id>`. It preserves
  the opaque object API and is the reference game-asset path. A future direct
  SD/file-cluster-to-VERA transfer may improve upload speed after measurement.
- Current Z80 and 6502 VERA SD block reads and writes use platform-specific
  assembly loops for the 512-byte payload after the command/token framing remains
  in C. Z80 hardware testing showed much faster ROM/stage/system loading and
  resident file reads, plus a modest write-heavy command speedup. The 6502 path
  builds and validates on the host and still needs hardware timing/correctness
  testing.
- Z80 and manufactured-PCB 6502 data banking are hardware-validated. Keep normal apps on the allocator and
  catalog-object API; `BANK.COM` alone owns raw mapping and direct file-to-bank
  diagnostics. Both platforms implement the same app-facing ABI.
- Always measure compiler output. Changes that look smaller in C can grow on
  z88dk or cc65.
- Keep 32-bit arithmetic out of resident code unless it is truly required.
  Current pattern: apps that print 32-bit file/media sizes carry the formatter
  locally.
- Keep `DEBUGOUTPUT` as the single debug flag, default off.

## Build And Validation

- Use the normal make targets so SD output folders are regenerated with the
  current binaries. Do not rely on a separate manual SD-copy stage.
- Run both target builds for shared code changes:
  - `make z80`
  - `make 6502`
- Watch the size reports, not just compile success. The important resident
  outputs are `SYSTEM.BIN`, `STAGE0.BIN`, sector-rounded room, and app sizes for
  commands that link FAT write support.
- After changing an OS vector layout, update:
  - `OS_ABI_VERSION` in `src/include/os.h`
  - CPU call-gate ABI constants
  - `ABI.md`
  - all apps by rebuilding both targets

## FAT And File Commands

- Keep read/path/metadata operations resident when they are common app services.
  All FAT mutation operations, including `TOUCH.COM` creation and `ECHO.COM`
  replacement/append, remain linked into their relevant `.COM` apps so
  `SYSTEM.BIN` carries no FAT/SD write path.
- The MCP7940N RTC/date-time milestone is complete. Mutation apps already share
  `app_fat_timestamp.c` for RTC validation and FAT date/time packing.
  RTC absence or failure must never make an otherwise valid file operation fail;
  retain `1980-01-01 00:00` as the deterministic fallback.

## RTC And I2C

- The hardware-validated bus uses PB0/PB1 through a 74LS07 for SCL/SDA drive-low
  and PC3/PC2 for bus-level sense. Both bus lines use 4.7k pull-ups to +5V.
- The installed 6pF 32.768kHz crystal uses 10pF from X1 to ground and 8.2pF from
  X2 to ground as the documented starting values. The tested 10pF/10pF pair also
  starts, but final frequency accuracy depends on pin and board stray capacitance.
- Keep generic bus operations in `src/drivers/i2c.c`, MCP7940N policy in
  `src/drivers/rtc_mcp7940n.c`, user date/time behavior in `DATE.COM`, and raw
  line/scan/SRAM/phase/MFP diagnostics in `UTILS/I2C.COM`.
- Preserve the validated I2C read timing: allow target data setup while SCL is
  low and assemble received bits directly into caller storage. The original
  shorter timing and cc65 local accumulator produced false zero-byte reads.
- Setting date or time must stop the oscillator when required, write BCD fields,
  write and verify `ST`, wait for `OSCRUN`, and preserve the other calendar half.
- The ATtiny host reader retains its C message API. The 6502 byte reader uses
  C; Z80 uses `common/input_adapter_z80.asm` for predictable clock phases above
  120 us at 10 MHz. Link it into both the resident system and INPUT.COM.
  The 6502 C reader uses direct constant-register MMIO and an explicit volatile
  sink in its delay loop; discarded volatile expressions were optimized away
  by cc65. The transport guest requires minimum 120-us phases at 10 MHz and
  unchanged non-clock GPIO bits. See basic/completed/INPUT_STACK_PERFORMANCE.md for measurements.
  Cycle/model acceptance does not establish physical ATtiny timing acceptance.
- Write-capable apps should use app-local block/FAT initialization and should not
  require new resident OS vectors by default. A small exception is shared path
  resolution: ABI `0x0016` exposes the resident resolver because read and write
  apps all need the same current-directory and `A:` drive rules.
- FAT/media metadata cache lives in the resident FAT layer, not at a hard-coded
  public RAM address. Apps should use the OS vector to invalidate it after
  successful writes rather than poking state directly.
- Current VERA SD media-change handling is manual. Use the resident
  `media refresh` command after SD-card swaps; do not add automatic card-change
  detection unless future hardware/backend support exposes a reliable signal or
  cheap probe.
- New destructive behavior should be conservative first. Prefer "new destination
  only", explicit failures, and non-recursive wildcard behavior before adding
  overwrite or recursive behavior.
- Current path support handles nested 8.3 traversal through the shared FAT path
  layer. Keep new file commands on that shared resolver instead of adding
  one-slash parsing in app-local write modules.
- FAT filenames are 8.3 only for now. Do not add long filename support or create
  LFN entries unless that is explicitly prioritized.
- `DIR.COM` displays FAT write timestamps. New entries use the validated RTC
  when available, falling back to `1980-01-01 00:00` on absent/invalid clock data.
- Do not add a runnable `FORMAT.COM` for the single boot drive. It would mostly
  erase the SD card the system is executing from. Keep any future work as
  lower-level media/FAT primitives until there is a safe second target or a
  dedicated utility mode.
- Error text should be consistent through `app_print_fat_error()` where possible.
- A future file-handle API could make write-capable apps smaller by centralizing
  open/read/write/close state and common FAT mutation code, but it would spend
  scarce resident `SYSTEM.BIN` space. Treat handles as a measured design change,
  not an automatic cleanup.
- Read-only file handles are now resident ABI `0x0018`: up to four simultaneous
  sequential read handles. Keep write handles separate until their resident size
  cost is measured against the large FAT write apps.
- Do not restore file create/replace/append to the resident ABI without a fresh
  size measurement. `TOUCH.COM` and `ECHO.COM` now carry those write paths
  locally to protect `SYSTEM.BIN` space.
- Moving delete into the OS was measured and is a good future candidate, but is
  currently deferred to preserve `SYSTEM.BIN` headroom. Measured cost/savings:
  6502 `SYSTEM.BIN` +601 bytes, `DEL.COM` -13671 bytes, `COPY.COM` -648 bytes,
  `MOVE.COM` -648 bytes; Z80 `SYSTEM.BIN` +505 bytes, `DEL.COM` -12262 bytes,
  `COPY.COM` -551 bytes, `MOVE.COM` -551 bytes. It would add one ABI vector and
  resident `fat_delete.c`; `DEL.COM` would become a thin ABI app while
  `COPY.COM`/`MOVE.COM` would still keep the copy/write stack.

## Duplication Guidance

- Remove duplicate helper logic when it can be shared without increasing resident
  size or making small apps carry large features.
- Some duplication is deliberate. Separate `.COM` apps may duplicate tiny path or
  directory-entry helpers to avoid dragging a large shared implementation into
  unrelated commands.
- In the FAT write family, `fat_write_common.c` owns reusable low-level helpers:
  8.3 formatting, raw directory entry fill, FAT entry writes, free-cluster scan,
  and cluster-chain free.
- `fat_copy.c` should use those common helpers, but may keep its own
  create-directory-entry scan if factoring it out would make `ECHO.COM`,
  `TOUCH.COM`, or other small write apps larger.

## User-Facing Conventions

- Shell prompt includes the current directory, for example `A:\>` at the root
  and `A:\UTILS>` in the utilities directory.
- Bare application names search the current directory, then `OS/`, then
  `UTILS/`. Explicit paths bypass this fixed search list.
- Hex output should use `$` prefixes; decimal should be used where users expect
  human counts and sizes.
- `DIR.COM` is the primary directory listing app. `LS` aliases to `DIR.COM`.
- `TYPE.COM` is the primary file-print app. `CAT` aliases to `TYPE.COM`.
- Prefer DOS/CP/M-like command names and behavior when it does not add major
  complexity or resident size.

## SD App Layout

- Keep source files under `src/apps/os`, `utils`, `games` and `diag` to mirror
  their output categories; shared app-linked code belongs in `common`.
- Generated SD roots keep normal shell commands under `OS/`, hardware utilities
  under `UTILS/`, games under `GAMES/` and recent VERA diagnostics/benchmarks under
  `DIAG/`. [Source and staging layout](../src/apps/README.md) owns the grouping.
- The fixed shell search path makes both OS commands and utilities available by
  bare name; explicit forms such as `OS\DIR` and `UTILS\INPUT api 20` also work.

## Documentation

- VERA SPI follow-up: original rev4 RTL uses Slow Clock `$02` and Auto-TX `$04`;
  the user-identified module repository `jburks/vera-module` agrees at pinned
  `rev4-clean` commit `65bd5378df14f63354c74bbf189820299debd834`. Use that
  module-specific behavioral baseline for this register. The installed R48.156.1
  observation now confirms `$02/$04`; old guest `$10/$20` flags are ignored.
  The shared driver is corrected. Do not make the emulator reproduce the old
  guest constants silently.
  The full installed R48.156.1 binary is now identified, with the same image
  assumed on Z80 by user direction; its original source revision remains unknown.
  See [VERA_SPI_REVIEW.md](hardware/VERA_SPI_REVIEW.md) and the
  [compatibility observation](hardware/VERA_COMPATIBILITY.md). Establish actual
  remaining behavior from retained observations and validate explicit/Auto-TX
  SD access. Both guest boots and the driver/card bridge pass; physical boot
  acceptance of the staged STAGE0/SYSTEM/SD updates is still pending.

- Whenever new functionality is added to the system, account for it in the
  emulator in the same change or a linked, explicit emulator backlog item.
  Update affected board/device models, accuracy gaps, UI, replay/snapshot state,
  and regression coverage as needed. Guest-only features should run unchanged
  and gain an acceptance workload. Record pending hardware validation; never
  silently omit a system feature. See [EMULATOR_PLAN.md](EMULATOR_PLAN.md).

- Keep `ABI.md`, `MEMORY_LAYOUT.md`, and `ROADMAP.md` aligned with measured
  builds after memory map, ABI, loader, or command-set changes.
- After each major code change, finish the host build/size check first, then
  update the docs while hardware testing is happening so the measured state does
  not drift out of date.
- Document paused ideas instead of deleting the context. Extended banking,
  deeper paths, resident overlay services and compatibility shims remain future
  work; BASIC's private app-local overlays already exist in APP_OVERLAYS.md.

## Compiler artifact containment

Keep the output root navigable: normal build/deployment folders stay stable;
standalone logs go under `output/logs`, test products under `output/tests`, and
audits/profiling/baselines under `output/experiments/<label>`. Put one-off helper
scripts in their experiment, not the output root. Pass custom OUTDIR through
to the actual build, so experiments cannot silently overwrite normal artifacts.
See [output layout and organizer](BUILD_OUTPUT.md); `make organize_output`
preserves and groups historical auxiliary files without deleting results.

Keep all compiler objects, listings and temporary work under output, including
failed/interrupted builds. The shared `cc65_compile.ps1` runner supplies explicit
per-target object paths before source arguments (cl65 processes -o in order)
and uses that target's object directory as its working directory. Native
6502 Make/ROM wrappers and BASIC/VI overlay builds use it. Source/include/output
paths are resolved before changing directories, with compiler switches treated
case-sensitively (-C configuration differs from -c compile-only). Run
`scripts/test/test_compiler_paths.ps1` for the deliberate failure/spaced-path check;
byte-identical app, writer, ROM and kernel comparisons verify the build-only
change. Apply this containment rule to new toolchain entry points as ports grow.
