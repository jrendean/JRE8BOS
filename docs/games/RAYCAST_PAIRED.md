# RAYCAST fused 65C02 casts and paired VERA columns

2026-12-08. The user reports the [preceding native batch](RAYCAST_KERNELS.md)
working better on Z80 and almost playable on 65C02, and selected all four next
performance targets together. This batch preserves the viewport, controls and
game rules. Numerical timings below are emulated cycles at 10 MHz; physical
comparison of these new artifacts remains pending.

## Implementation

- A fused 65C02 `rc_cast` implements setup, bounded grid traversal and texture
  coordinates behind the existing C signature. The former C setup/native-walk
  combination stays selectable. Zero/tiny axes, ties, 32-step exits and the
  distinction between raw texture distance and clamped projection distance
  retain their original integer behavior.
- Cache exact angle-dependent reciprocal terms lazily by column. Position,
  subcell fractions, map/door contents, hit distances and textures remain live.
  A zero reciprocal marks an unfilled entry; every real/saturated term is
  positive. Angle changes clear entries, BSS clearing invalidates cached launches,
  and the cache pointer is null outside each callback-free ray scope. The full
  initial direction-and-reciprocal cache exceeded the 65C02 memory budget and
  was reduced rather than relaxing the stack gate. 65C02 stores 320 bytes of
  exact reciprocals; Z80 has room for the full 640-byte direction/reciprocal
  cache. `RAYCAST_Z80_DIRECTIONS=off` selects its smaller comparison variant.
- Shared C configures two stride-160 VERA address ports for adjacent viewport
  stripes. Private paired transport leaves load each of the 144 RAM bytes once
  and write DATA0 and DATA1. 65C02 unrolls four pairs per branch with absolute
  unindexed MMIO stores; Z80 unrolls eight pairs using the board's established
  low-eight-bit I/O decode. DATA1's previous address/increment is captured once
  and restored on every graphics exit, including cancellation/module failure.
  Every write scope leaves CTRL=0; no input/audio callback occurs within it.
- Wall RAM fills share four stores per 65C02 branch and sixteen Z80 LDI copies
  per branch after their remainder. The frozen wall raster and bounds remain.

C references and ordinary C interfaces remain. No OS ABI, ROM, SYSTEM, adapter,
emulator/device, stack/window or global compiler-profile change is included.
All code and procedural assets are original. The engine/menu private revision
remains 6; install the three matching game files as one set.

## Measurements and reproduction

Fresh baseline binaries, maps and SD images are under
`output/tests/raycast-paired/baseline`, with selected/isolated variants beside
them. `scripts/performance/profile_raycast_paired.ps1` records walking, an angle change and
walking at the new angle, substituting one fallback at a time before restoring
and staging the combined selection. Frame timers begin after the requested pose
change is observed and end at completed rendering, sampled every 1,000 cycles.
They exclude command-delivery/sample wait and are not average FPS.
[Raw cycles and scopes](RAYCAST_PAIRED_FRAMES.csv).

| CPU / sample | Preceding batch | Selected batch | Less time |
| --- | ---: | ---: | ---: |
| 65C02, straight walking | 158.6 ms | **107.4 ms** | **32.3%** |
| Z80, straight walking | 254.3 ms | **217.0 ms** | **14.7%** |
| 65C02, fresh angle | 158.1 ms | 120.2 ms | 24.0% |
| Z80, fresh angle | 259.4 ms | 250.3 ms | 3.5% |
| 65C02, walking at new angle | 157.9 ms | 109.1 ms | 30.9% |
| Z80, walking at new angle | 259.7 ms | 222.1 ms | 14.5% |

Exact reuse helps straight movement more than turning. Cache misses and clearing
add a small cost to fresh angles, so the cold-angle result is reported separately.
The full Z80 cache improves warm walking over reciprocal-only reuse (227.3 ms)
while adding 2.4 ms to its fresh-angle sample (247.9 ms). It remains faster than
the preceding hardware package for both samples.

The 65C02 C-setup/native-walk comparison takes 125.0 ms versus fused 107.4 ms,
with all other changes retained. Its isolated benchmark ends at `$7DF0`, beyond
the release stack gate; it is never shipped. Wall-scope work drops from 198,828
to 170,188 cycles on 65C02 and from 425,430 to 399,990 on Z80. Profiles use
exclusive call scopes within a wider input/wait window: bucket sums are not the
movement timer denominator. The paired setup/transport now has explicit buckets,
so C call/setup overhead may move between categories.

The serial writer comparison takes 128.1 / 230.6 ms (65C02/Z80), versus paired
107.4 / 217.0 ms. Disabling angle reuse gives 118.9 / 240.4 ms for straight
walking and 118.7 / 244.4 ms at a fresh angle. The serial comparison uses the
same column wrapper, which has more call overhead than the preceding inlined
renderer; use the before/after package table for the actual overall gain.

Selected COM sizes are 19,151 / 16,919 bytes (65C02/Z80). 65C02 frontend
code/data/BSS ends at `$7CE9`, retaining 535 bytes to its stack top and the
required 512-byte gate; observed stack use remains 189 bytes. Z80 fixed BSS
ends at `$7D74`, below `$7E00`; observed stack minimum remains `$8186`, above
the `$8000` floor. Engines are unchanged at `$25FB` / `$2153`. No reserved
window or stack gate was expanded to make the cache fit.

Build/stage: `make raycast`. On an existing base system, use
`make -o system_6502 -o system_z80 app_6502_RAYCAST app_z80_RAYCAST`, followed by
`scripts/build/stage_raycast.ps1`. Staging refreshes both managed emulator images.
`make test_raycast_guest` runs models, native probes and full guest/fault checks;
after separate model/probe runs, `scripts/test/test_raycast.ps1 -GuestOnly -Faults`
runs just the production guest and memory gates.

Fallbacks: `RAYCAST_CACHE=off`, `RAYCAST_COLUMNS=serial` and
`RAYCAST_6502_CAST=c` select the corresponding comparisons. The paired C leaf
is independently tested with `scripts/test/test_raycast_native.ps1 -Kernel columns
-Reference`; omit `-Reference` for native transport. Existing C wall and scalar
ray fixtures remain independent of the new assembly.

## Validation and handoff

All model, paired/native wall and production guest checks pass on both CPUs.
The two-second held streams produce 19 steps at both detail settings, within
the fixture's sample-phase allowance, with stable release, empty queues and
zero dropped commands. Observed video counts equal device counts. 40-ray moving
updates take 88.2 / 186.8 ms (65C02/Z80). Title/help/settings, key/door/medkits,
hit-flash expiry, four damage arrows, simultaneous shot/attacked audio,
terminal states, cached relaunch, setup cancellation, module faults and console/
palette/PSG cleanup pass. Initial viewport bytes match the preceding package on
both CPUs ([hashes](RAYCAST_PAIRED_VIEWPORT.csv)). Idle viewport writes remain
zero, and neither write port temporarily erases sampled gun/crosshair bytes.

The paired probe compares all 128 KiB of VRAM after writing all 80 columns,
forces a source-page crossing and requires exactly 23,040 DATA0/DATA1 writes.
It also checks DATA1 address/increment restoration and CTRL=0. The guest's
transient-pixel observer now counts both ports; a correct final screenshot alone
cannot conceal a temporary foreground erase. Native and C paired probes pass
on both CPUs, as do all 13,728 frozen wall-raster cases.

Model coverage includes repeated warm rays at changed poses and door states,
angle changes, direct casts after cached rays, zero/tiny directions, fractional
cell edges and the independent all-angle ray oracle. The retained cache must
never substitute for a live grid walk.

Logs are `output/logs/raycast-paired-models.log`, `raycast-paired-cache-full.log`,
`raycast-paired-{columns,columns-c,wall}.log`, `raycast-paired-guest-<cpu>.log`
and the per-case profiling logs named in the raw CSV. The final full Z80 cache
was rechecked against the frozen model after the smaller-cache experiments;
unchanged standalone span/even-rectangle/foreground/projection checks also pass.
[Artifact identities](RAYCAST_PAIRED_ARTIFACTS.csv) and
[source identities](RAYCAST_PAIRED_SOURCES.csv) identify the shipped selection.

Packages: `output/releases/RAYCAST-PAIRED-<cpu>-20261208.zip`. Extract all three
GAMES files together and run `GAMES/RAYCAST` to force reload. No ROM/SYSTEM or
adapter update is required. Restart an existing emulator to use its refreshed
SD image. The narrow physical check is relative held walking/turning speed at
80/40 rays plus solid gun/crosshair and concurrent shot/attacked feedback.
