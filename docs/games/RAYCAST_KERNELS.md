# RAYCAST native compositor, projection and fused Z80 rays

2026-12-08. The user reports that Z80 remains slow on hardware, while 65C02 is
better, and selected all four proposed native improvements as one combined
handoff. This extends the [preceding speed pass](RAYCAST_SPEED.md). The game
rules, artwork, controls and compiler optimization profiles are unchanged.
These measurements are emulated cycles. The user subsequently reports that the
combined batch works better on Z80 and is almost playable on 65C02. This accepts
the relative hardware improvement; no numerical physical timing is claimed.

## Selected implementation

- Precompute actor head/body/chest/feet spans once per frame. The screen-space
  record remains 13 bytes per actor. Private C-callable compositors on both
  CPUs draw actors, pickups, gun, flash and crosshair into the same RAM column
  before either stripe reaches VERA. Z80 uses seeded LDIR fills; 65C02 uses
  bounded indexed RAM stores. No callback or device access occurs in a leaf.
- Fuse Z80 cast setup, reciprocal calls, grid traversal and texture calculation
  behind the existing `rc_cast` C signature. The earlier standalone DDA leaf
  lost against inline C because its adapter populated/copied a work record.
  This version avoids that adapter. It resolves the live checked engine map
  once per cast and reuses the faster C reciprocal. Traversal is bounded to 32
  steps; zero/tiny direction handling, tie ordering and raw-distance texture
  coordinates retain the reference behavior.
- Native bounded actor projection on both CPUs. Map deltas are at most 4096
  and sine/cosine magnitudes at most 256, so signed 24-bit products and sums
  suffice. Sum complete products **before** rounding Q8 toward zero. Cached
  sine/cosine use a validity bit reset by ordinary BSS clearing. The C routine
  remains in `game.c` for fallback and independent 32-bit tests remain separate.
- Unroll 65C02 VERA source copying in groups of four, after 0..3 leading bytes.
  Count zero never reads the source. Every DATA0 store remains absolute
  unindexed; source indexing may cross a RAM page normally.

All routines retain their C ABI, callee-preserved state and checked input/output
regions. Scratch is private and nonreentrant; the boards' disconnected IRQs and
callback-free scopes preserve that contract. There is no OS, ROM, adapter,
emulator/device, memory-window or compiler-speed-profile change. All code and
procedural art remain original; no external resources were borrowed.

The private module revision is **6**. Remove the unused private Q8 table export
and omit its now-unused production C implementation when native projection is
selected. This recovers enough low-window code for 65C02 projection; its engine
still ends at `$25FB`, with five bytes spare. Install COM and both OVL files
together. The public OS/SDK ABI is unchanged.

## Measurements

Fresh baseline builds/images are saved at `output/tests/raycast-kernels/baseline`;
the preceding report identifies the source/artifact baseline. Selected binaries,
maps/images and individual C fallbacks are saved beside it. Both emulated CPUs
run at 10 MHz. The controlled timer starts **after movement is observed** and
ends at completed rendering. It excludes serial delivery and command-sample
wait; it is neither total input latency nor average FPS. Completion is sampled
at 1,000-cycle intervals. [Raw frame/profile evidence](RAYCAST_KERNELS_FRAMES.csv).

| CPU | Preceding build | Combined build | Less time |
| --- | ---: | ---: | ---: |
| 65C02 | 186.0 ms | **158.6 ms** | **14.7%** |
| Z80 | 327.1 ms | **254.3 ms** | **22.3%** |

One C replacement at a time, with every other combined change retained:

| Replacement | 65C02 update | Z80 update |
| --- | ---: | ---: |
| Precomputed C foreground | 181.8 ms | 289.1 ms |
| C projection | 166.1 ms | 265.8 ms |
| Inline C cast | unchanged | 298.0 ms |

Every selected native replacement improves its combined-game comparison.
Differences are not additive: sample timing, command/wait phases and shared
setup also change. Four-byte transfer improvement is separately visible in
the unchanged transfer call scope below and in the exhaustive span probe.

Z80 ray-scope work drops from 1,140,806 to 707,850 cycles. 65C02 DATA0-copy scope
work drops from 320,800 to 294,560 cycles. Projection now takes 10,875 / 22,397
cycles in the profiled 65C02/Z80 update. Profiles are exclusive call scopes,
including the surrounding input/wait window: their sums are not the denominator
of the movement timer. The new foreground/wall buckets split work previously
charged to other/memory; do not compare those bucket names as equivalent scopes.

## Reproduction and validation

Build/stage with `make raycast`; `make test_raycast_guest` adds independent
models, native probes, real guest lifecycle/input/combat/audio checks and
missing/corrupt-module recovery. For unchanged base systems, the app-only build
is `make -o system_6502 -o system_z80 app_6502_RAYCAST app_z80_RAYCAST`, followed
by `scripts/build/stage_raycast.ps1`. Staging refreshes both managed emulator SD images.
After separate model/native-probe runs, `scripts/test/test_raycast.ps1 -GuestOnly -Faults`
runs just the production guest, memory gates and module-failure checks.

`scripts/performance/profile_raycast_kernels.ps1` rebuilds the combined selection, substitutes
one C fallback at a time, records controlled updates, then restores/stages the
combined build even after a failed measurement. Logs are under
`output/logs/raycast-kernels-*`; source/artifact identities are retained in
[sources](RAYCAST_KERNELS_SOURCES.csv) and [artifacts](RAYCAST_KERNELS_ARTIFACTS.csv).

Fallback controls: `RAYCAST_FOREGROUND=c` selects the precomputed C compositor;
`RAYCAST_Z80_CAST=c` selects inline C casting. The older standalone Z80 DDA
experiment requires both `RAYCAST_Z80_CAST=c RAYCAST_GEOMETRY=native-both`.
`scripts/build/build_raycast_engine.ps1 -Machine <cpu> -CProjection` builds the matching
C projection module; stage it after building the frontend. A normal game build
restores native projection. Existing wall/ray/transfer fallback controls remain.
The 65C02 C-compositor benchmark ends at `$7D6B`, exceeding the release stack
gate; it is an isolated comparison artifact, never a hardware package. The
selected native build retains that gate.

The selected COM sizes are 19,001 / 16,592 bytes (65C02/Z80), down from
19,467 / 17,491. 65C02 frontend code/data/BSS ends at `$7B0A`, leaving 1,014
bytes to its software-stack top and retaining the 512-byte release gate;
observed stack use is 189 bytes. Z80 fixed BSS ends at `$7AEF`; observed stack
minimum is `$8186`, above the `$8000` floor. Engines end at `$25FB` / `$2153`.

Focused fixtures compare 2,400 foreground columns with the frozen former
height-derived raster, preserving source/work records and output guards.
Projection compares 28,800 cases against signed 32-bit whole-sum arithmetic:
all 128 angles, both signs, zero, near-integer fractions, cancellation and map
boundaries. The independent ray oracle covers all 128 x 80 initial rays, other
rooms/fractions/door states, plus 675 direct casts across zero/tiny axes and
fractions 0/1/255. Existing 13,728 wall cases and all 256 VERA span lengths remain
gates. The latter checks all 128 KiB of VRAM, page-crossing sources, untouched
tails and exactly 32,640 DATA0 writes.

All model, native span and production guest checks pass on both CPUs. Both
80-ray held-input samples produce 19 steps in the two-second window; both
40-ray samples produce 20, within the fixture's phase allowance. Release is
stable, queues drain to zero, and no commands are dropped. Observed video
counts equal device counts. The 40-ray moving-update samples are 126.2 / 213.6
ms. Cached relaunch, title/help, settings, key/door/medkits, hit-flash lifetime,
four damage directions, simultaneous shot/attacked sound, terminal states,
setup cancellation, console/palette/PSG restoration and missing/corrupt modules
pass. First unchanged idle updates write zero viewport bytes; moving traces
show no transient gun/crosshair erase. Initial viewport bytes match the prior
build on both CPUs ([hashes](RAYCAST_KERNELS_VIEWPORT.csv)).

Full logs: `output/logs/raycast-kernels-models.log`,
`raycast-kernels-final-guest.log`, `raycast-kernels-{sweep,transfer}{,-c}.log`
and `raycast-kernels-{combined,c-foreground,c-projection,c-cast}-<cpu>.log`.

## Hardware handoff

Use the matching package under `output/releases/RAYCAST-KERNELS-<cpu>-20261208.zip`.
Extract its three files into GAMES together, then launch `GAMES/RAYCAST` to force
a reload. No ROM or SYSTEM update is needed. Restart an already-running emulator
to use its refreshed image.

Compare held walking/turning at 80 rays and at 40 rays (`V`), then fire beside a
sentinel and check hit/attacked feedback. The user reports relative improvement
on both boards, with 65C02 almost playable; further performance work remains.
The game still redraws columns progressively and has a low visual frame rate;
this batch does not claim full-frame buffering or Doom compatibility.
