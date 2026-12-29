# BASIC bitmap entry and clear performance

Implemented 2026-12-02; hardware-accepted on both systems by user report in the bitmap-entry follow-up. Baseline: `c74880b`,
the preceding batch accepted on both systems. This is a separate follow-up.

`SCREEN 1` now clears the framebuffer before enabling bitmap display. This
prevents old demo contents or uninitialized VRAM appearing during the clear.
Shared bitmap clears use a platform C helper that writes 256 bytes directly
to DATA0. Z80 reuses the existing port-write assembly; 6502 uses constant,
unindexed MMIO stores. No new assembly or BASIC-only native dependency is added.
TEXTDEMO shares the helper; GAME binaries remain byte-identical.

Input/cancellation checkpoints remain every 256 bytes. Source/string capacity,
bank allocation, OS ABI, stack reservations and clear semantics are unchanged.

## Measurements and validation

Warm `SCREEN 1:CLS 1:SCREEN 0`, including two clears and command overhead:

| CPU | Baseline cycles | New cycles | Reduction |
|---|---:|---:|---:|
| 6502 | 25,227,000 | 15,624,000 | 38.1% |
| Z80 | 44,846,000 | 27,736,000 | 38.2% |

These are emulator cycles, not physical timings or isolated fill-loop timings.
Both warm runs perform zero SD reads. BASICDEV grows by 12 bytes on 6502 and
25 on Z80; its code/BSS ends at $7C87/$7515. Memory gates pass on both CPUs.
Only BASIC.COM and BASICDEV.OVL change among the eight BASIC package files.

Both compiler register-model fixtures pass, checking exact fill length,
invalid-color behavior, cancellation bounds and display remaining in text mode
during initial clear. Twelve focused guest runs pass: screen entry, devices,
graphical PRINT, four sprites, transport and native TEXTDEMO on each CPU.
The entry check inspects all 38,400 bytes before bitmap display is enabled.
The preceding batch's 140-case sweep remains historical acceptance; it was
not rerun for this bounded change.

Local evidence: `output/screen-clear-*.log` and
`output/tests/basic/screen-clear/` baseline/candidate snapshots. Both staged
SD packages and managed emulator images contain the new files.

## Recorded hardware procedure (accepted on both CPUs)

Update OS/BASIC.COM and OS/BASICDEV.OVL together from the matching CPU's
`output/sd` directory. Other BASIC files are unchanged from the accepted batch.

1. Run `BASIC BASIC/DEMOS/PRINTGFX.BAS`, wait for the labels, then press Q.
2. Run `BASIC BASIC/DEMOS/SPRITES.BAS`, wait for four diamonds, then press Q.

At entry, the old picture/garbage should stay hidden while the framebuffer is
cleared. Clearing should be faster; a short pause before the picture remains
expected. No repeat of input, save/load or the earlier six-scenario batch is
required. TEXTDEMO.COM is also updated in GAMES for users of that native demo.
