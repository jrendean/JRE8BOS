# Raycaster space, rendering and input refinement

2026-12-10. The hardware-validated predecessor is committed as `14a35a5`.
This pass batches the authorized memory, rendering and responsiveness work.
New levels, enemies, music and saves remain deferred. The combined automatic
physical comparison passes on COM3/COM4, with both boards back at the root prompt.

## Implementation and contracts

On 6502, projection, column composition, text/HUD and minimap share a private
scratch union. Those phases never nest; checkpoints only collect input/time.
Simultaneously live values remain in the same record: digit strings coexist
with the text cursor, minimap coordinates coexist with map-cell temporaries,
and HUD snapshots retain their volatile qualifiers. The camera-moved flag
stays outside the union because it lives across projection. This recovers 51
bytes of BSS with identical linked code size and fixed-work cycle totals in
the isolated trial. Z80 retains ordinary locals: sharing everything there
added 294 code bytes and failed the image gate.

Both CPUs reuse the door-open model event instead of a redundant shadow byte,
and handle pickup-map updates under one change check. Untimed RAYBENCH messages
are shorter; BEGIN/END/DATA fields and measured work remain unchanged.

Z80 can reuse the most recent complete wall image in RAM when exact height
and canonical style match and foreground composition left the buffer clean.
The cache resets on every render invocation. Skipped columns do not mutate
its pixels; input checkpoints do not draw or advance the simulation. Actor
occlusion, gun, crosshair and flash still compose normally. Native foreground
fills mark the buffer dirty, including the 6502 direct crosshair store. The
portable compositor implements the same flag contract. A conservative false
dirty result only repaints; a false clean result is forbidden. Existing raw
transport source/register/VRAM checks and the independent composed-column
oracle remain enabled.

The broader cache replaces Z80's previous pair-only path by default. Keeping
both costs more code and gives worse fixed work and actor-scene maxima. The
old pair path remains selectable: disabling the new cache restores its default,
or `RAYCAST_Z80_WALL_PAIR=on` forces it for comparison. Cache metadata stays
static on Z80 to reduce indexed stack accesses; every frame invalidates it.

The generic cache is optional on each CPU; the 6502 trial exceeds its memory
gate and is not staged. Instead its sampled-row transfer loop processes four
rows per branch, versus two before. This preserves each DATA0/DATA1 byte pair
and the 40R row pattern. Eight rows per branch still exceed the budget when
combined with input handling.

Fire/use character taps received during rendering can merge into the oldest
unconsumed command. With an empty queue they remain latched until the regular
sample. Movement commands stay FIFO; consuming an edge creates no extra model
step, and held fire still repeats through the existing cooldown. Simulation
remains 10 Hz, bounded to eight queued steps; enemy movement, damage and weapon
rules are unchanged. This removes an additional sampling boundary when a
command is already waiting. It is not a claim of higher simulation frequency
or uniformly lower presentation latency. Other device-edge policy remains
unchanged.

## Emulator results

Fresh controls and candidates use the unchanged 10 MHz model. These are
fixed-work milliseconds per picture, not physical-board results or sustained
play FPS. Each mean includes two 32-picture trials.

| CPU | Mode | Before | Selected | Change |
| --- | --- | ---: | ---: | --- |
| 6502 | 40 | 85.365556 | 85.392747 | 0.03% slower |
| 6502 | 40R | 76.518038 | 75.822872 | 0.91% faster |
| Z80 | 40 | 148.045331 | 145.123084 | 1.97% faster |
| Z80 | 40R | 131.567511 | 128.607042 | 2.25% faster |

Paced workloads retain 32/32 pictures on 6502 and 23/25 on Z80, with 32
commands, matching pose/health and zero drops. Open/near-wall Z80 scene maxima
improve in all modes; five-actor 80 improves about 1.7%. Five-actor 40/40R
maxima increase 0.15%/0.11% (3,000/2,000 cycles), a small measured tradeoff for
the broader reuse test. On 6502, 40R scene maxima improve 0.3..0.9%; 80/40
are unchanged except a 1,000-cycle five-actor 80 increase (0.08%). These are
three-frame scenario maxima, with full values in the scene CSV.

| Resource | Before | Selected |
| --- | ---: | ---: |
| 6502 game COM bytes | 19,264 | 19,300 |
| 6502 game RAM end | $7CFF | $7CEF |
| 6502 benchmark RAM end | $7CE5 | $7CC8 |
| Z80 game COM bytes | 19,091 | 19,066 |
| Z80 benchmark COM bytes | 19,123 | 19,114 |
| Z80 game BSS end | $7D67 | $7D6A |

6502 retains the full 512-byte software-stack reserve and has 17 bytes before
its gate, versus one previously. Its isolated 51-byte BSS saving partly funds
the input and four-row code. Z80 image headroom becomes 134/86 bytes for
game/benchmark; BSS grows three bytes. Both overlays are unchanged; the 6502
engine still has only five spare bytes. The four-row transfer fixture takes
205,000 cycles versus the predecessor's 211,000 at two rows.

The unchanged normal viewport SHA-256 on both CPUs is
`3D69486E93166C796E7DA240282FA6041B928412D950FFD91918B4B025EF5D1B`
(BMP pixel data offset `54+64*640*4`, length `288*640*4`).

Rejected combinations stay under `output/tests/raycast-refine`: whole-workspace
Z80 sharing exceeds the image gate; generic-cache 6502 reaches $7D3F;
four/eight-row 6502 transfers before removing redundant UI state reach
$7D02/$7D36. The compacted four-row selection fits. Pair-plus-cache Z80 has
worse actor tails and only about 1.1%/1.3% fixed-work gains; broader reuse
alone is selected. Oversized candidates were not staged or run.

## Physical validation

Both updated boards pass all eight trials: 32 commands per trial, zero drops,
matching final pose/health and root-shell return. The serial runner checked
each installed benchmark's directory size against the selected artifact.
Paced picture counts remain 32/32 on 6502 and 23/25 on Z80.

| CPU | Mode | Previous physical ms/picture | Current physical | Emulator | Difference from emulator |
| --- | --- | ---: | ---: | ---: | ---: |
| 6502 | 40 | 85.572031 | 85.412031 | 85.392747 | +0.02% |
| 6502 | 40R | 76.081719 | 75.999688 | 75.822872 | +0.23% |
| Z80 | 40 | 148.010313 | 145.037969 | 145.123084 | -0.06% |
| Z80 | 40R | 131.578438 | 129.206250 | 128.607042 | +0.47% |

Z80 improves about 2.0%/1.8% against the preceding physical run. The small
6502 differences (0.19%/0.11%) do not establish a meaningful physical speed
gain under UART receipt/polling uncertainty. All fixed windows agree with the
unchanged emulator within 0.5%; no device or clock-model adjustment is needed
for this workload. This remains a bounded fixed-pose/held-turn comparison;
quick fire/use adapter delivery and subjective feel are not measured by it.

Raw transcripts and timing rows are frozen at
`output/tests/raycast-refine/accepted-{6502,z80}-physical.txt` and
`accepted-physical.csv`. Previous physical rows are preserved under
`output/tests/raycast-portable/accepted-physical.csv`.
Use `scripts/performance/report_raycast_refine.ps1 -IncludePhysical` to validate and export
the [physical measurements](RAYCAST_REFINEMENT_PHYSICAL.csv).

## Evidence and reproduction

Fresh baseline and selected artifacts, maps, images, exact input hashes and
captured sources live under `output/tests/raycast-refine/{baseline,accepted}`.
Use `scripts/performance/profile_raycast_candidate.ps1` with `-CaptureSources`, then
`-Frozen -Scenarios`, for each CPU; use distinct driver-log names because the
runner owns its benchmark log. Identical 6502 game/overlay hashes allow reuse
of the compact4 game and scene checks for the selected default build.

The selected package is staged in `output/sd/6502/GAMES` and
`output/sd/z80/GAMES`, including RAYBENCH.COM. Managed emulator SD images are
refreshed. No release ZIP is needed. `scripts/performance/report_raycast_refine.ps1`
checks captured sources and staged hashes and writes the linked evidence:

- [Fixed work, paced pictures and video counts](RAYCAST_REFINEMENT_TIMING.csv)
- [80/40/40R open, near-wall and five-actor maxima](RAYCAST_REFINEMENT_SCENES.csv)
- [Artifact sizes and SHA-256](RAYCAST_REFINEMENT_ARTIFACTS.csv)
- [Exact captured build inputs](RAYCAST_REFINEMENT_SOURCES.csv)

Focused validation uses `tests/games/raycast/control_test.c` with the real
sampler, consumer and input decoder: late/empty-queue taps, movement FIFO,
held/released fire, reset and bounded overload run on both compilers. Native
foreground-cache checks compare 4,800 full/sampled columns against the frozen
independent raster and require every clean result to preserve all RAM bytes.
The four-row transfer fixture checks all VRAM guards, page crossing and DATA1
restoration. `scripts/test/test_raycast.ps1 -GuestOnly -Faults -Machine 6502,z80`
checks the staged game, cached restart, combat/HUD/audio, input release,
cancellation, missing menu, corrupt engine and resource restoration.

The combined SD handoff and automatic board comparison are complete; no
additional update or benchmark repeat is pending. Quick fire/use feel remains
a play-test observation. No ROM, IRQ routing, emulator device model, clock,
overlay format or renderer quality setting changes are part of this pass.
