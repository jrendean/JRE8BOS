# BASIC batch: six hardware scenarios per system

Batch dated 2026-12-02. Automatic validation is complete; the user reports all six scenarios pass
on both systems (2026-12-02). This completes acceptance of this bounded batch. This guide replaces the earlier per-change manual lists for this batch.
The GUI emulator does not need to be running: tests use headless CPU emulation
and isolated, copy-on-write SD images.

## Delivered scope

- Shared comparison results, narrower exact integer division guard and removal
  of unused memory-module numeric-write code recover overlay space.
- String/MID$ commits use the smaller control module; LET string assignments
  skip redundant numeric preparation. [The intermediate performance report](STRING_PLACEMENT.md)
  retains its original frozen measurements; the final measurements below include
  the new features as well.
- Graphical PRINT and zero-based LOCATE share one formatter with console PRINT
  and use the existing shared bitmap text renderer. Values are formatted before
  any overlay change; no evaluator stack frame survives a swap. The cursor is
  four fixed bytes. Text wraps/clips at 40x30; scrolling is future work.
- SPRITE x,y[,visible[,slot]] supports four independent instances of the loaded
  16x16 image. Slots 0..3 map to hardware 0,2,3,4. Hardware sprite 1 is reserved
  for the OS console cursor. One shared mapping/lease implementation hides app
  slots on entry/exit/error/Ctrl-C and leaves the cursor slot alone.
- Native VERA transfer and sprite helpers are separate source units from mode/
  palette code, so a consumer can link the needed functions without importing
  the whole display implementation. BASIC and native GAME/TEXTDEMO use the same
  C functions. Native app frames incur no BASIC parsing/mailbox/overlay costs.
- cc65 compilation uses explicit per-target output objects and a contained
  working directory, shared by Make/ROM and BASIC/VI builds. Success, deliberate
  failure, spaced paths and cwd restoration are checked. Byte-identical BASIC,
  VI, writer, native apps, ROM and kernel checks verify this build-only change.

## Deployment

Both staged CPU folders and managed emulator images are updated. Use the matching folder:

- Copy all eight BASIC files from `output/sd/<cpu>/OS` to `OS`.
- Copy `BASIC/TESTS/BATCHCHK.BAS`, `BASIC/DEMOS/PRINTGFX.BAS` and `BASIC/DEMOS/SPRITES.BAS` to the same relative paths on the card.
- Copy GAME.COM and TEXTDEMO.COM from its `GAMES` folder to GAMES. Existing
  GAME.SPR and VBITMAP.BIN assets are unchanged and must be present.

No ROM, kernel or ATtiny update is needed. Managed emulator images match those staged files.

## The six checks (five launch commands)

Repeat this list once on 6502 and once on Z80. Earlier controls, SAVE/LOAD,
editor, audio and general release scripts are not additional manual requirements.

1. Run `BASIC BASIC\TESTS\BATCHCHK.BAS`. It validates strings, MID$, LEN and signed/
   string comparisons automatically; expect `PASS: STRING/MID$/COMPARISON`.
2. That same file prompts you to type `hello` and press Enter. Expect
   `PASS: STRING INPUT/PRINT`, then `BATCH CHECK COMPLETE` and the shell.
   A FAIL message identifies the check; no inline BASIC commands are needed.
3. Run `BASIC BASIC\DEMOS\PRINTGFX.BAS`. Wait for white labels/numbers on blue,
   including -32768,32767 and the WRAP text crossing the right edge. Press Q;
   expect PRINT COMPLETE and the normal shell display.
4. Run that same PRINTGFX command again. Wait for its labels, then press Ctrl-C.
   Expect Break and the text shell. The program stays in a loop, so there is
   no need to press Ctrl-C quickly during loading.
5. Run `BASIC BASIC\DEMOS\SPRITES.BAS`. Wait for four diamonds across the screen and
   the Q label. Press Q; expect SPRITES COMPLETE and the normal text shell.
6. Run `GAMES\GAME GAMES\VBITMAP.BIN`. Wait for the bitmap and diamond, then
   press Q. Expect GAME: returned to text console and the shell. This checks a
   direct native consumer of the changed shared helpers; no audio test is needed.

## Measurement and acceptance

All regions retain their original bounds. The control cache occupies the
previously unused portion of BASIC-A before the input ring; source/string
capacities and the peak 14 banks/four catalog slots are unchanged. Private
format 14 and OS ABI 002E are unchanged; deploy matching app files together.
The 6502 frontend has nine bytes free, engine 30, string overlay 98 and memory
overlay 362. Further expansion needs measured code-space recovery/repartitioning.

The [final cycle profile](BASIC_BATCH_PROFILE.csv) compares with the accepted
[baseline](STRING_PLACEMENT_BEFORE.csv), using 26 identical workload rows on
both snapshots. All result/cycle/cache-byte checks pass; warm runs have no SD
reads. Warm string cycles fall 9.8%/10.2%, and LET strings 37.8%/38.1% on
6502/Z80. The larger control image and formatter cost short scalar samples
5.7%/4.3% more cycles and three-PRINT samples 6.6%/6.2% more. Array/LEN samples
cost about 2.6-3.5% more, graphics 0.6-1.0% more. This is a measured placement/
feature tradeoff, not a universal speedup; emulator cycles do not establish
physical timing. See the reference for exact language contracts.

The self-checking BATCHCHK example is verified on both CPU emulators, including
its expected failure message for incorrect input. These two new cases were added
incrementally to the frozen sweep without replaying its 138 passing cases.

Both CPU focused pixel/native-game/native-text tests, compiler media/overlay
fixtures, language suites and memory gates pass. All 140 frozen release cases pass (70 per CPU), including sustained input,
recovery, stack limits and module faults. Sampled minimum stack margins are
129 bytes on 6502 and 64 on Z80, compared with 145/66 in the accepted baseline;
the stack reservations themselves are unchanged. Sampling is not a worst-case
proof. Hardware acceptance passes on both systems by user report (2026-12-02).

The [frozen manifest](BASIC_BATCH_MANIFEST.csv) contains 22 app/kernel hashes;
[results](BASIC_BATCH_RESULTS.csv) record all 140 passes. Local release roots are
`f4499b7f61904d769511260cfbdedc48` (6502) and
`ef0ee52087374bb58e62230c51583323` (Z80). All frozen hashes remain unchanged.
The [deployment manifest](BASIC_BATCH_DEPLOYMENT.csv) adds the examples and
records 28 matching staged hashes. Both managed emulator images are refreshed.
The full eight-file BASIC packages grow from 95,999 to 99,614 bytes on 6502 and
82,925 to 85,623 on Z80; this is local code-space recovery plus features and a
runtime tradeoff, not a reduction in total stored size. No hardware retest is
needed for the byte-identical compiler-path-only builds.

The [non-audio backlog](../BASIC_NEXT_WORK.md) retains larger image/resource,
scrolling, storage, language and numeric work. The system-wide sharing review
continues in ROADMAP. Audio/PSG and emulator feature development remain paused;
using the existing emulator for tests does not change those boundaries.
