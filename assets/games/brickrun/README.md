# BRICK RUN editable resources

`game.json` contains five original 8x5 health maps (0 empty, 1..3 contacts),
sixteen RGB12 colors and three 16x16 palette-index sprites. Index zero is
transparent for sprites. Original geometric artwork/layout attribution is in
the source; no downloaded/commercial game assets are required.

Run `scripts/build/generate_brickrun_assets.ps1` to regenerate the committed C headers
under src/apps/games/brickrun. `-Check` validates them without changing files.
Both game make targets run generation; tests check that source/output agree.
Resources are embedded in the COM, so no additional SD files need staging.

| Resource | VERA allocation / encoding |
| --- | --- |
| Bitmap | $10000..$195FF; 320x240 packed 4bpp; cleared before display |
| Ball | $1D000..$1D07F; 16x16, high nibble is left pixel |
| Paddle segment | $1D080..$1D0FF; same format; three adjacent instances |
| Menu pointer | $1D100..$1D17F; arrow with a top-left hotspot; shares slot 0 outside play |
| Palette | $1FA00..$1FA1F; sixteen RGB12 entries, green/blue byte then red |
| Sprite slots | Hardware 0,2,3,4; OS cursor slot 1 remains reserved |
| Font/cursor image | Existing SDK console font and cursor regions are read/preserved, not overwritten |

Shared session cleanup restores palette, viewport, text mode and owned sound.
See [BRICKRUN](../../../docs/games/BRICKRUN.md) for implementation, controls, validation
and the remaining complete-game gates. Sounds are short original PSG data in
the controller source and use the shared finite sequencer.
