# RAYCAST repeated ray setup and transfer follow-up

2026-12-08. The user reports that the preceding [turning/feedback build](RAYCAST_FEEL.md)
looks nice and performs better on 65C02, and requested further performance work.
This pass preserves the game, detail settings and rendering output. Both CPU
emulator suites pass; physical timings for these new artifacts are unmeasured.

## Kept changes

- Cache direction and unsigned magnitudes by camera angle. Walking changes
  position, not direction; map and player-position work remain live in every
  cast. A high-bit key marker makes zeroed BSS invalidate the cache on cached
  launches, including angle zero. Camera-plane products stay unsigned 16-bit,
  with signs applied after shifting to preserve truncation toward zero.
- Copy pairs in the 65C02 DATA0 loop, handling one leading byte for odd lengths.
  Zero count still performs no source access/write. All side-effecting MMIO
  stores remain absolute unindexed; source reads remain ordinary indexed RAM.
- Use a private Z80 RAM-column leaf with seeded LDIR fills and sparse seams.
  It preserves IX/IY and its checked five-byte C input record, touches only the
  144-byte output region, and performs no I/O/callbacks. The C reference remains
  selectable with `RAYCAST_WALL=c`; the scalar ray reference is selectable with
  `RAYCAST_RAYS=reference`. Release memory gates still apply to experiments.
- Stop initializing native DDA result fields that the bounded walk always
  overwrites. Draw static setting labels at scene creation; setting changes
  redraw value cells. These changes recover frontend space without expanding
  any reserved memory region.

Both frontend compiler profiles retain SO3/size (Z80) and static-locals/Os
(65C02). A Z80 speed-profile experiment improved the measured update to 321.1 ms,
but produced **zero held-SNES turn steps** where the established profile produced
20 with the same fixture. It was rejected despite passing the numeric models
and initial-frame benchmark. Logs retain that negative result; it is not shipped.

The private package revision is **5**, reflecting ownership of static settings
labels by the menu module. Replace COM and both OVL files together. The public
OS/SDK ABI and ROM/system/adapter firmware remain unchanged.

## Measurements

Fresh preceding binaries/images were saved under
`output/tests/raycast-speed/baseline`. Both CPUs run at simulated 10 MHz with
disconnected IRQ inputs. The controlled moving-update timer begins after the
fixture observes movement and ends at completed rendering, excluding serial
delivery and the command-sample wait. It is not average FPS or total input latency.
[Raw cycles](RAYCAST_SPEED_FRAMES.csv).

| CPU | Preceding build | Selected build | Reduction |
| --- | ---: | ---: | ---: |
| 65C02 | 205.5 ms | **186.0 ms** | **9.5%** |
| Z80 | 357.3 ms | **327.1 ms** | **8.5%** |

Read-only call profiles show 65C02 ray work dropping from 700,826 to 571,602
cycles and transfer work from 377,280 to 320,800. Z80 ray work drops from
1,271,126 to 1,140,806 cycles. Its column workload drops from 7,803,000 C cycles
to 5,789,000 native cycles for 1,024 columns, with identical checksum 3467.
The probe includes common setup/checksum work and samples completion every
1,000 cycles. Native/C column output is also compared exhaustively over the
supported height/texture combinations and six boundary colors.

65C02 COM/data/BSS ends at `$7CD7`: 553 bytes to the software-stack top,
including the required 512-byte reserve. Observed stack use remains 189 bytes.
Z80 COM is 17,491 bytes, fixed BSS ends at `$7AC6`, and its observed stack minimum
remains `$8186`. Engines still end at `$25FB` / `$21AA`; the 65C02 low window has
only five bytes spare. No stack gate, boot-vector area or low window was relaxed.

## Validation and reproduction

`make test_raycast_guest` builds/stages both CPUs and runs the models, native
probes, real guest lifecycles and missing/corrupt-module recovery. The suite now
includes a sweep of **every span length 0..255**, with forced source page crossing
and comparison of all 128 KiB of VRAM. Exactly 32,640 DATA0 writes must occur;
each destination-page tail remains untouched. The sweep uses ordinary lower
VRAM, avoiding palette/PSG register masking. Native and C versions pass on both
CPUs. Reproduce independently with `scripts/test/test_raycast_native.ps1 -Kernel sweep`
and the same command with `-Reference`.

Both production compilers pass the independent 128 x 80 ray oracle, map/collision
and game models. Both native column leaves match the frozen prior raster for
13,728 cases and preserve output guards/input records. Cached launches, hit
presentation after forced timer expiry, all four damage arrows, concurrent
shot/attacked audio, key/door/health, terminal states and full cleanup pass.
The initial game viewport matches the preceding build byte-for-byte on each CPU.
[Viewport hashes](RAYCAST_SPEED_VIEWPORT.csv).
First unchanged idle updates still write zero viewport bytes; moving/shot traces
show no transient gun/crosshair erase.

Both detail settings produce 20 nominal held-turn steps in the two-second
stream, stable release, an empty adapter queue and no dropped commands. Clock
counts match the device totals or include one initially pending VSYNC. The full
test includes the release/stability tail. The rejected compiler variant is kept
in `output/tests/raycast-code-speed` only, outside shipping staging.

Logs: `output/logs/raycast-speed-final-test.log`,
`raycast-speed-final-profile-<cpu>.log`, `raycast-speed-wall-{native,c}.log`,
`raycast-speed-transfer-sweep*.log`, and the rejected
`raycast-speed-z80-speed-guest.log`. The existing emulator is unchanged.

## Combined handoff

[Artifact identities](RAYCAST_SPEED_ARTIFACTS.csv) and
[source identities](RAYCAST_SPEED_SOURCES.csv) identify this update. Both managed
emulator images contain it. Packages are
`output/releases/RAYCAST-SPEED-6502-20261208.zip` and
`output/releases/RAYCAST-SPEED-z80-20261208.zip`, each with matching
GAMES/RAYCAST.COM, RAYENG.OVL and RAYMENU.OVL plus instructions/checksums.
No ROM update is needed. A short move/turn comparison in the same room is the
remaining physical performance check; the earlier feature checklist is not
reopened by this equivalent-output optimization.
