# BASIC scrolling and sprite resources

Implemented and automated checks passed on both CPUs (2026-12-02). GFXCHK.BAS also passed on both physical systems by user report (2026-12-02); this milestone is complete. Math helpers and
BASIC audio END/error/Ctrl-C mute and recovery already pass on both physical
systems; those checks do not need repeating.

`SCROLL rows[,color]` explicitly scrolls the bitmap upward by 1..30 text rows,
fills the exposed area and adjusts the graphical PRINT cursor. Four independent
128-byte, 16x16 packed-4bpp sprite images can be loaded with
`SPRLOAD "path"[,image]` and selected with
`SPRITE x,y[,visible[,slot[,image]]]`. Image and slot IDs are 0..3.
The loader accepts literal image IDs; positioning accepts numeric expressions.
Loading hides all four leased sprites; invalid or incomplete loads cannot be
selected. The OS cursor remains reserved and sprites do not move with scrolling.
See the [reference](../BASIC_REFERENCE.md) for the full language contract.

The bitmap copier, sprite loader and sprite visibility helper are shared C SDK
services, directly usable by native games without BASIC. Cancellation is checked
at most every 256 bitmap bytes. The copier handles incrementing and stalled
DATA0 reads. The FILE overlay now owns scrolling and sprite loading; its existing
paired cache with MEM is reused. No banks, stack space, source capacity, resident
ABI or private format version were changed. Matching BASIC format-16 files remain
required; FWRITE remains version 12.

## Automated evidence

- Both production compiler fixtures verify scrolling boundaries, exact bitmap
  contents, guards, cancellation and both DATA0 read behaviors.
- Twelve focused guest regressions cover resources, existing sprites, graphical
  PRINT, math and read channels across both CPUs.
- Final-package resource guests additionally verify all four image payloads,
  attribute addresses, cursor preservation, hide-on-reload and Ctrl-C recovery.
- Language/shared-service fixtures and both memory gates pass. Audio example
  guests also pass against the hardware-accepted math package; audio code is
  unchanged in this batch.

[Results](GRAPHICS_RESOURCES_RESULTS.csv) identify the scope of each guest run.
[Package hashes](GRAPHICS_RESOURCES_MANIFEST.csv) identify the deployed candidate.
Detailed logs remain under ignored `output/`; reproduce with
`scripts/test/test_basic.ps1`, `scripts/test/test_bitmap_scroll.ps1` and
`tests/basic/smoke.ps1 -Case graphics-resources` after building both targets.
Current sizes are recorded in [APP_OVERLAYS](../../sdk/APP_OVERLAYS.md).
The 6502 string overlay has only seven bytes free; future additions still require
measured placement or space recovery.

## Recorded hardware acceptance (passed on both systems)

From the matching `output/sd/<cpu>` folder, update these files under `OS`:
`BASIC.COM`, `BASIC.OVL`, `BASICCTL.OVL`, `BASICIO.OVL`, `BASICMEM.OVL`,
`BASICFIL.OVL`. The other three package files match the accepted math package.
Add `BASIC/TESTS/GFXCHK.BAS` and `BASIC/TESTS/ICON0.SPR` through `BASIC/TESTS/ICON3.SPR`.
No ROM, resident OS or ATtiny update is needed.

Run once on each system:

```text
BASIC BASIC/TESTS/GFXCHK.BAS
```

No interaction is needed. The initial top line scrolls away, the next line
becomes the top line and new text appears at the bottom. Four distinct images
(red square, green diamond, yellow ring and white cross) remain fixed while the
bitmap scrolls. After several seconds, text mode returns and prints
`GRAPHICS CHECK COMPLETE`. Report any missing image, incorrect scroll or error.

This acceptance closes the selected BASIC feature milestone. The procedure above is retained for reference, not a recurring hardware request. Remaining
sound work starts with shared timed PSG effects; larger language/storage features
remain explicitly deferred in [BASIC_NEXT_WORK](../BASIC_NEXT_WORK.md).
