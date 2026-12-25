# RAYCAST Z80 foreground and cast setup batch

2026-12-09. The installed [dispatch/transfer batch](RAYCAST_Z80_DISPATCH.md)
passes COM4 validation at 158.76/142.34 ms per fixed picture in 40/40R,
about 2.3%/2.0% faster than its predecessor. The board completes 21/23 paced
pictures, drops no commands and returns to the root prompt. Its fixed means
remain within about 0.1% of the unchanged 10 MHz emulator. That comparison does
not establish general device accuracy or end-to-end input latency.

This selection is installed and physically validated on COM4 at 157.25/140.88 ms
per fixed picture: about 1.0% faster in both modes. Paced runs retain 21/23
pictures, no drops and root-prompt return. The physical means are within about
0.2% of the emulator. Exact output and the simulation are unchanged.

## Retained changes

- Native actor coverage replaces the C span loop behind the same ordinary
  C-callable interface. It clears all 80 identity masks, checks all eight
  projected records and clips their inclusive spans. Height still owns
  visibility; depth tests and far-to-near ordering remain in the compositor.
  The helper uses no scratch RAM and preserves source records and registers.
- The ray caster reads its four word arguments sequentially from the ordinary
  C argument block. With the already-selected local map storage it can leave
  IX/IY untouched, avoiding indexed loads and their save/restore work. Its own
  temporary push is balanced; no stack borrowing or ABI change is involved.
  Player coordinates and map contents remain live for every cast.
- Before unpacking a foreground work record, the native compositor returns
  when a column is outside 35..44 and has no eligible actor coverage. All
  weapon, muzzle flash and crosshair pixels are inside that interval. Columns
  that may draw anything retain the full compositor, live depth checks and
  exact 40R sampling. C composition and coverage references remain available.

## Measurements and rejected experiment

Controlled emulator fixed-picture means at 10 MHz, two trials per mode:

| Selection | 40 ms/picture | 40R ms/picture | Game bytes |
| --- | ---: | ---: | ---: |
| Installed baseline | 158.600 | 142.264 | 18982 |
| Native actor coverage | 158.233 | 141.895 | 18959 |
| Sequential cast arguments | 158.512 | 142.174 | 18979 |
| Foreground early return | 157.368 | 141.032 | 19012 |
| Combined selection | 156.910 | 140.574 | 18986 |
| Rejected quarter-fraction shortcut | 158.409 | 142.073 | 19013 |

The combined selection saves about **1.1%/1.2%** fixed work. Paced runs retain
21/23 pictures, 32 commands, matching final pose/health and zero drops. The
finite paced windows fall from 3494.9/3441.1 to 3457.8/3389.4 ms; these are
whole diagnostic sequences, not command-latency measurements.

All nine scene maxima improve:

| Mode | Open before/after ms | Near wall before/after ms | Five actors before/after ms |
| --- | ---: | ---: | ---: |
| 80 | 167.5 / 164.9 | 84.9 / 84.2 | 226.3 / 225.2 |
| 40 | 140.1 / 137.6 | 61.4 / 60.9 | 200.6 / 199.6 |
| 40R | 126.3 / 123.8 | 59.0 / 58.8 | 184.1 / 183.0 |

The independent quarter-fraction experiment used exact shift/add shortcuts
for fractions 64 and 192. It passed the arithmetic oracle and slightly improved
fixed windows, but added 31 bytes and slowed 80-column near-wall work from
84.9 to 85.4 ms and 40R from 59.0 to 59.3 ms. It was removed from production.
Frozen binaries, options and helper source remain under the `quarter` snapshot.

For fixed trial zero, exclusive foreground work falls from 4119484 to 3728380
cycles and preparation from 2388153 to 2273156. Rays fall from 7547756 to
7519596; wall painting, transfer and input costs are unchanged. Wall painting
and transfer remain larger opportunities, with strict source/pixel contracts.

Game/benchmark COMs are **18986/19018 bytes**, four bytes larger overall,
leaving **214/182 bytes** before the initialized-image limit. BSS remains
7D72/7D74 hex; no RAM is added. Engine headroom remains 942 bytes. Both overlays
and the 6502 files are unchanged. Observed stack minima remain 8185/818E hex.

## Validation and evidence

Both all-angle ray shards pass against the independent C oracle, including warm
cache reuse, live map/door changes, fractions and ordinary calls. The fused model
also passes direct zero/tiny/signed-axis, ties, texture, collision and turn-wrap
checks. The arithmetic oracle now includes every 16-bit delta at fractions 64
and 192, in addition to existing zero/unit/half/boundary cases.

Coverage checks sweep every byte value at span edges, reversed/clipped spans,
overlap, disappearance and immutable source records against an independent
per-column predicate. The compositor passes its 4800 full/half frozen-raster
cases, including occlusion, weapon/flash/crosshair, source and guard checks.
Production benchmarks check 18080 column returns for exact full-column pixels,
source preservation and registers. Scene probes pass in all three modes.
Production gameplay, attacked/shot audio, held input/release, help, doors/keys,
end states, cached restart and both module-failure cleanup checks pass. Those
runs verify another 8054 exact column returns. The normal viewport SHA256 stays
`3D69486E93166C796E7DA240282FA6041B928412D950FFD91918B4B025EF5D1B`.
Full production evidence is recorded in
`output/logs/raycast-z80-setup-selected-guest.log`.

Evidence: [timings](RAYCAST_Z80_SETUP_TIMING.csv),
[scenes](RAYCAST_Z80_SETUP_SCENES.csv), [exclusive costs](RAYCAST_Z80_SETUP_COST.csv),
[artifacts](RAYCAST_Z80_SETUP_ARTIFACTS.csv),
[source identities](RAYCAST_Z80_SETUP_SOURCES.csv).
Frozen candidates live under `output/tests/raycast-z80-setup`, with
`combined` selected. Logs use `output/logs/raycast-z80-setup-*`.
Baseline scene logs are the preceding frozen dispatch selection; no historical
build is reconstructed from current defaults. Cost CSVs exclude the subsequent
cancellation probe. Each newly built candidate retains its input hashes and
explicit make options alongside the artifacts.

## Reproduction and handoff

Defaults select `RAYCAST_Z80_COVERAGE=native`, `RAYCAST_Z80_CAST_ARGS=stream`
and `RAYCAST_Z80_FOREGROUND_SKIP=on`. Previous paths remain selectable with
`COVERAGE=c`, `CAST_ARGS=indexed` and `FOREGROUND_SKIP=off`. Streaming arguments
require `RAYCAST_Z80_CAST_LOCAL=on`. Hold the other options fixed for isolated
comparisons. The quarter shortcut is a rejected experiment, not a build option.

Build with `make -o system_z80 app_z80_RAYCAST app_z80_RAYBENCH`, copy
RAYBENCH.COM into `output/sd/z80/GAMES`, then run
`scripts/build/stage_raycast.ps1 -Machine z80`. The selected frozen artifacts were
promoted without recompilation. `scripts/performance/report_raycast_z80_setup.ps1` checks
selected/staged identities and regenerates this batch's evidence.
`scripts/test/test_raycast.ps1` retains reference coverage/composition and adds the
native coverage, early-return and streaming-cast checks.

That combined Z80 GAMES handoff is complete. Frozen UART/CSV evidence is
`output/tests/raycast-z80-setup/selected-physical.{txt,csv}`; the
[physical trials](RAYCAST_Z80_SETUP_PHYSICAL.csv) record both installed builds.
No further update is needed for this selection.
