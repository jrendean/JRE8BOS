# Current-system capacity recovery, 2026-12-24

User-selected NEXT_WORK item 9, before provenance and licensing. Cover both
6502 and Z80: boot ROM, stage0, resident services, apps/overlays and their shared
drivers/SDK/runtime. Inspect maintained firmware, host/tools and generated-source
boundaries for relevant duplication too; record dispositions rather than claiming
a new audit of upstream vendor cores. Existing independent oracles and genuine
CPU/bus differences must remain independent.

## Baseline and evidence

Fresh baseline source is recorded in
`output/experiments/capacity-20261224/baseline-source.json`. Both full native
builds run sequentially with unchanged flags and custom OUTDIR
`output/experiments/capacity-20261224/baseline`; source is frozen during those
builds. They do not replace the accepted production SD folders. Build logs and
per-CPU receipts are under `output/logs/capacity-20261224/`.

The existing inventory/clone finder runs with its own output directory at
`output/experiments/capacity-20261224/source-audit/`. Matches are candidates,
not evidence that contracts or costs permit merging. The preceding completed
audit and accepted optimization reports remain reference evidence.

Starting accepted constraints: 6502 SYSTEM has three bytes of image headroom,
EDIT's fixed frontend five bytes and ELIB four bytes in their existing regions.
Fresh measurements must cover all images and distinguish payload, initialized
data, BSS, stack reserve and bank ownership. Report net costs and critical-region
headroom, including any deliberate trade between code, BSS and stack.

## Execution gates

1. Finish fresh both-CPU builds and inventory linked module/region costs.
2. Review duplication, dead state/wrappers, accidental link dependencies,
   repeated copies and width/lifetime choices. Prioritize exhausted resident
   and editor regions, then other apps/overlays and shared backing services.
3. Implement bounded, measured batches. Compare shared C and optional native
   candidates where justified; retain only demonstrated improvements with
   explicit behavior, placement, stack/bank and timing limits.
4. Run targeted checks per batch and commit coherent code/evidence changes.
   Parallelize only isolated guest jobs; keep shared compiler writers serialized.
5. Finish the complete applicable acceptance sequence once the selected code
   work is stable. Stage one coherent update and scope physical checks to changed
   files/behavior; do not reopen accepted UI/emulator investigations.

Native assembly is authorized by the user for measured performance/memory needs
in this pass. Public interfaces remain C and CPU-specific mechanisms stay behind
them. No new processor, IRQ wiring, license policy or unrelated feature is
introduced merely to obtain a smaller size report. Memory-boundary enlargement
is not counted as reclaimed capacity.

## Candidate/result ledger

Both fresh full builds and their memory validation passed at `6c42c78` with
the installed cc65/z88dk flags unchanged. System images reproduce the accepted
31997/26949-byte sizes (6502/Z80).

### Resident console and string primitives

Keep the four 96-byte history slots, 96-byte draft, input/event contracts and
cursor image. Reuse resident `sys_strcmp`, `sys_strlen` and already-linked
`memcpy` instead of private console loops. Generate the same four solid cursor
bytes instead of keeping a 32-byte bitmap. This is SYSTEM-only; ROM is unchanged.

The 6502 build selects original native implementations of three `sys_util.h`
contracts: strcmp, strchr and strlen. Rightmost argument uses cc65 A/X, other
pointer uses the callee-cleaned C stack. Only caller-clobbered runtime zero page
is used; no new BSS, writable code, banks, interrupt changes or persistent state.
The portable C implementations remain for Z80 and reference builds. strcmp
preserves the exact -255..255 difference, strchr includes the terminator and
high-bit chars, and length/pointer arithmetic crosses pages with 16-bit results.
These routines are project-written from the existing C contracts, not imported
library source. Public vector signatures/offsets and compiler flags are unchanged.

| Image | Before | After | Reclaimed | Image headroom after |
| --- | ---: | ---: | ---: | ---: |
| 6502 SYSTEM | 31997 | 31727 | 270 | 273 |
| Z80 SYSTEM | 26949 | 26841 | 108 | 2855 |

Z80 resident limit is `$F800-$8400=29696`: 26841 rounds to 27136,
leaving 2560 bytes of sector-rounded reserve. The image headroom is 2855;
the rounded reserve is deliberately reported separately.

Both original-C and replacement console fixtures pass on sim65 and Z80 ticks:
insertion/backspace, history eviction/duplicate suppression, prefix changes,
draft/cursor restoration, truncated recall/canaries and exact one-time sprite
bytes. Both string versions pass all 65536 byte-pair exact differences,
page-spanning equal/different/search/length cases, NUL/high-byte search,
repeated-call stack cleanup and retained copy/wildcard behavior. Recipes are in
`scripts/test_control.ps1`; baseline runs omit `JRE8BOS_NATIVE_STRINGS` and the
native source. Receipts/logs are under `output/logs/capacity-20261224/`.

### Editor capacity candidates

In progress: contiguous per-buffer state copies with checked layouts, reuse of
inactive flat scratch for sector-sized ELIB reads, and a bounded nonreentrant
6502 restore adapter. A forward/decrement restore-loop trial grew Z80 EDIT.COM
by 13 bytes and was rejected. Final measurements and guest acceptance pending;
the initial source scan alone does not establish a safe merge or saving.
