# VI lifecycle and shared text-buffer audit

2026-12-05, against `69245d7`. This bounded audit covers all four
`src/apps/os/vi/` files, `app_text_buffer.c/.h`, VI build/test recipes and the
relevant BASIC frontend startup/cleanup path. It does not close the BASIC
parser, other apps or repository-wide audit.

## Findings and ownership

The fixed VI frontend owns the document and editor-code catalog objects.
`vi_model.c` owns modal editing policy over logical document offsets;
`vi_screen.c` owns ASCII loading, viewport/shadow rendering and input dispatch.
On save, the model yields before the frontend loads the shared FAT writer.
The frontend then restores the editor from its bank-backed code cache.
The text buffer owns gap offsets and scratch/cache bytes, not FAT or terminal
services. No new private filesystem, mapper or duplicated OS service is added.

**A16: stale cache-object cleanup.** A bare COM rerun clears BSS but retains
initialized DATA. VI reset its document ID at entry, but retained the old cache
ID. If allocation failed on the next run, cleanup could release an unrelated
object that reused that ID. Both IDs now receive the invalid sentinel at entry;
the cache ID lives in BSS. The fixture runs the production frontend with an
independent catalog fake, preserving DATA while clearing frontend BSS between
calls. It checks successful launches, first/second/third bank allocation failure,
full catalog, partial bank cleanup and preservation of a foreign object.
The old frontend fails the cached-relaunch assertion; both compiler targets pass
the fix. BASIC already resets its owned object IDs and runtime phase at entry;
that path needs no equivalent change. Its wider parser/module review remains open.

**A17: narrow-gap copying.** Gap movement capped its 64-byte scratch transfer by
the gap size. A nearly full document with a one-byte gap consequently made two
bank calls per moved character. The scratch buffer already reads the entire
chunk before writing it. Moving toward the target means that each write cannot
overwrite the next unread chunk, even with overlap. Removing the redundant cap
preserves this ordering and allows full scratch chunks. The existing zero-gap
case still changes only the gap position. No workspace or bank is added.

The independent flat reference checks 1,200 randomized edits, narrow gaps and
both movement directions; capacity/bank-boundary and I/O-failure checks remain.
For a 255-byte move across a one-byte gap, measured storage calls fall from
**510 to 8 in each direction**. This is a storage-call measurement, not a
physical timing claim or a promise about whole-editor speed.

**A18: test-build reuse.** VI's private compiler/startup/simulator setup is
replaced by `test_portable_fixture.ps1`, already used by other control fixtures.
This keeps both compilers and the independent model oracle, and routes compiler
objects to the fixture output directory. The lifecycle fixture uses the same
runner. Production build/ABI/compiler defaults are unchanged.

## Fresh build evidence

Same installed toolchains and production flags, fresh baseline from `69245d7`.
Sizes below are executable payloads, excluding overlay headers.

| CPU | Fixed frontend before → after | Editor overlay before → after | Fixed BSS before → after | Overlay BSS |
| --- | ---: | ---: | ---: | ---: |
| 6502 | 3433 → 3435 | 8850 → 8821 | 819 → 820 | 1979 |
| Z80 | 2549 → 2553 | 7472 → 7456 | 819 → 820 | 1981 |

The cache ID moves one byte from initialized DATA to BSS: total static RAM is
unchanged. The correctness fix costs 2/4 frontend payload bytes; the shared
gap-copy simplification saves 29/16 overlay bytes. All fixed/overlay placement
and stack-reserve gates pass. FWRITE.OVL is byte-identical to the baseline on
both CPUs. ROM, SYSTEM, BASIC and ATtiny binaries are not changed by this slice.

Reproduce from the repository root:

```powershell
scripts/build_vi.ps1 -Machine 6502
scripts/build_vi.ps1 -Machine z80
scripts/test_vi.ps1 -Guest
```

Fixtures and logs live under `output/tests` and `output/logs/vi-audit-*`.
The before-build artifacts live under `output/experiments/vi-audit/before`.
The guest suite covers normal edit/save/discard/load errors, typing/scrolling,
missing writer, corrupt editor overlay and full catalog on both emulated CPUs.
Its result and any remaining hardware scope are recorded in the audit ledger.

No externally sourced code is introduced by these changes. The source comments
explain the overlap invariant and fixed/overlay ownership for human maintainers;
the generic gap-buffer technique does not establish an external code origin.
