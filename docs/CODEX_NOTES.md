# Codex Notes For JRE8BOS

These are project-specific working rules for AI/code-assist work on JRE8BOS.
They capture decisions made during hardware bring-up and FAT/system-size work.

## Core Direction

- Keep 6502 and Z80 behavior aligned at the OS and app level. Platform-specific
  code is fine for startup, linker maps, CPU trampolines, and hardware access,
  but avoid separate user-visible features or divergent command semantics.
- Treat PCB constraints as real constraints. Do not assume GAL pins, address
  lines, or memory-mapped I/O can move freely unless the user explicitly says the
  hardware can change.
- Prefer conservative, testable steps. Build both targets after shared changes,
  and expect hardware validation to be the final truth.

## Memory And Size

- `SYSTEM.BIN` is precious. Avoid adding resident OS vectors or shared resident
  helpers unless several commands/apps need them or the resident system itself
  needs them.
- Prefer moving narrow features to `.COM` apps over growing the resident system.
  LCD, LED, debug/dump, raw block diagnostics, and FAT write operations should
  remain app-local unless they become broadly shared.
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
  - `make -j4 z80`
  - `make -j4 6502`
- Watch the size reports, not just compile success. The important resident
  outputs are `SYSTEM.BIN`, `STAGE0.BIN`, sector-rounded room, and app sizes for
  commands that link FAT write support.
- After changing an OS vector layout, update:
  - `OS_ABI_VERSION` in `src/include/os.h`
  - CPU call-gate ABI constants
  - `ABI.md`
  - all apps by rebuilding both targets

## FAT And File Commands

- Keep read/path/metadata operations resident only when they are common app
  services. Keep write/create/delete/rename/copy/mkdir/rmdir implementation
  linked into the relevant `.COM` app.
- Write-capable apps should use app-local block/FAT initialization and should not
  require new resident OS vectors by default. A small exception is shared path
  resolution: ABI `0x0016` exposes the resident resolver because read and write
  apps all need the same current-directory and `A:` drive rules.
- New destructive behavior should be conservative first. Prefer "new destination
  only", explicit failures, and non-recursive wildcard behavior before adding
  overwrite or recursive behavior.
- Current path support is intentionally shallow. Do not silently assume deep path
  traversal works until the shared FAT path layer is updated.
- Error text should be consistent through `app_print_fat_error()` where possible.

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

- Shell prompt is `A>`.
- Hex output should use `$` prefixes; decimal should be used where users expect
  human counts and sizes.
- `DIR.COM` is the primary directory listing app. `LS` aliases to `DIR.COM`.
- `CAT.COM` is the primary file-print app. `TYPE` aliases to `CAT.COM`.
- Prefer DOS/CP/M-like command names and behavior when it does not add major
  complexity or resident size.

## Documentation

- Keep `ABI.md`, `MEMORY_LAYOUT.md`, and `ROADMAP.md` aligned with measured
  builds after memory map, ABI, loader, or command-set changes.
- Document paused ideas instead of deleting the context. Banking, deeper paths,
  overlays, and compatibility shims are future work, not forgotten work.
