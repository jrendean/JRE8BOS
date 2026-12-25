# RAYCAST inventory pass

2026-12-09. First measured pass across all fourteen areas in the
[inventory](RAYCAST_OPTIMIZATION.md), authorized by the user after checkpoint
`7dfdd51`. This starts every area; it does not close every investigation.
The matching COM/engine/menu package uses private revision **8**.

## Selected changes and measurements

The native wall and foreground span helpers now paint only the 72 sampled RAM
rows in 40R. They retain the existing 144-slot column layout, leaving odd slots
untouched. Shared CPU-local fill leaves avoid duplicating the sparse fill loop.
Full modes still compose every row. Opaque foregrounds remain composed before
either VERA port is written.

Foreground preparation retains one old 13-byte actor record while replacing
each projection, rather than retaining a second eight-record array and copying
the array after every frame. Exact old/new bounds and record comparisons remain.
The Z80 angle cache invalidates just its 160 validity bytes instead of clearing
all 640 bytes; a miss rebuilds direction and reciprocal terms before use.
Both reciprocal implementations have an exact denominator-256 fast path.

Column transport establishes CTRL=0 once per render batch instead of repeating
that store for every column. Each column still explicitly selects DATA1 for
its address, then returns CTRL to zero. Audited intervening input/clock/audio
callbacks leave CTRL zero; a host assertion checks every native column entry
through the full guest suite. DATA1 state is restored on cleanup.

Controlled complete updates at 10 MHz, milliseconds, baseline → selected:

| Mode / phase | 65C02 | Z80 |
| --- | ---: | ---: |
| 80 / walking | 99.2 → 99.5 | 212.1 → 212.9 |
| 80 / fresh angle | 114.7 → 114.5 | 244.6 → 244.4 |
| 40 / walking | 85.2 → 85.3 | 185.5 → 186.2 |
| 40R / walking | 79.0 → 77.6 | 167.8 → 165.9 |
| 40R / fresh angle | 86.8 → 85.2 | 187.4 → 183.2 |
| 40R / warm angle | 81.6 → 80.1 | 173.5 → 168.5 |

This is a modest 40R improvement, with small full-mode regressions from sparse
dispatch/preparation overhead. The batch retains that explicit tradeoff for the
optional mode and memory recovery; it is not an across-the-board speed claim.
The snapshots are fresh builds with the same installed tools/flags. Timers start
after the pose change is observed and exclude command wait and scanout. These
are controlled samples, not physical timings or average FPS.
[Raw timings](RAYCAST_INVENTORY_TIMING.csv),
[scene samples](RAYCAST_INVENTORY_SCENES.csv),
[artifacts](RAYCAST_INVENTORY_ARTIFACTS.csv),
[source identities](RAYCAST_INVENTORY_SOURCES.csv), and
[viewport hashes](RAYCAST_INVENTORY_VIEWPORT.csv) identify the comparison. The
[physical console results](RAYCAST_INVENTORY_PHYSICAL.csv) record the separate
updated-board smoke checks.

Hardware feedback, 2026-12-09: the user reports both updated systems still work
fine, Z80 remains substantially slower than 6502, and 40R may feel slower than
40 in a quick comparison. This accepts continued basic operation; it is not a
numerical timing result or a separate heard-audio check. The apparent mode
ordering differs from the controlled emulator samples. Physical 40/40R benefit
is therefore unconfirmed; measure the same scene and input on each board before
choosing further sparse-fill or VERA changes. Keep the explicit mode choice.

The subsequent [physical mode benchmark](RAYCAST_BOARD_BENCH.md) measures that
bounded comparison on both boards: 40R reduces fixed-sequence render time but
does little for 6502 paced picture frequency; Z80 completes 18 versus 16 pictures
for the same 32 commands, taking slightly longer overall. This supplies physical
timing for 40/40R in the spawn scene without changing the revision-8 game binaries.
Other scenes, 80 mode, subjective presentation and heard audio remain separate.

## All fourteen areas

| ID | Work in this pass | Result / remaining boundary |
| --- | --- | --- |
| O01 | Read-only physical console/file inspection and paced serial lifecycle tool after the user copied the staged GAMES folders. | COM3=6502, COM4=Z80, 38400 8N1. Both installed COM sizes and both overlay headers match staged revision 8. Both launch twice, remain running through UART commands/mode switches, and return with Q/Ctrl-C. Both left at root prompt. Subsequent spawn-scene 40/40R timings are in the linked board benchmark; broader timing, image preference and heard audio remain separate. The agent performed no firmware or SD writes. |
| O02 | Removed duplicate projected actor array; measured final maps and stacks. | Frontend 6502 end `$7CE5` versus `$7CF8`, 27 versus 8 bytes before release gate. Z80 BSS end `$7D0D` versus `$7D74`, 243 versus 140 bytes below gate. Helpers spend much of the recovered space. Larger tables still need more recovery. |
| O03 | Native Z80 validity-only invalidation. | 160 stores replace 640-byte clear, live pose/map behavior remains independently checked. Fresh-angle improvement is measured for the combined batch, not attributed entirely to this leaf. 6502-only extra invalidation code was not justified for its small expected saving. |
| O04 | Exact denominator-256 fast path in native 6502 and C Z80 reciprocals. | Exhaustive arithmetic/model tests pass; cold/warm measurements above include it. The previously losing general Z80 assembly divider remains unselected. No approximate table or changed precision. |
| O05 | Added instruction-entry grid-step counts without target instruction overhead. | Initial room: 292 steps / 80 casts, maximum 4. Open-room three-turn probe: maximum 15; near wall: 1. Pointer stepping would add per-step maintenance and setup while signed coordinates/bounds remain necessary. No speculative traversal rewrite retained; open-room profile is now available for the next candidate. |
| O06 | Implemented native even-row fills and seam handling on both CPUs, with matching C fallback behavior. | Frozen full raster is the oracle: even bytes must match, odd bytes must remain guarded. Both modes pass all wall/foreground cases and the whole-game 40-to-40R comparison. |
| O07 | Replaced duplicate actor history; split preparation from projection/painting in the profiler. | Initial normal input-window preparation costs 51,206 / 80,379 cycles (6502/Z80). These are exclusive profile-window costs, not percentages of a single-frame timer. Old/new invalidation, actor removal and flash expiry pass. |
| O08 | Host shadow of viewport writes measures changed bytes and bounding row spans. | Normal first walk writes 23,040 bytes; 5,456 differ on either CPU. Ideal per-column bounding spans would write 17,262 bytes. This is an opportunity estimate: target metadata, comparison and setup costs are excluded. No previous framebuffer or unproven span transfer ships. |
| O09 | Batch CTRL initialization and explicit callback/ownership audit; live entry assertion. | One redundant CTRL write removed per column after batch setup. Full VRAM guards, page crossings, DATA1 restoration and unindexed 6502 stores pass. Extra transport unrolling remains size constrained. |
| O10 | Split command delivery-to-model sampling from pose-to-complete rendering; retain center timing and held-input backlog checks. | Initial normal UART delivery-to-model delay is 84.5 / 68.8 ms; delivery-to-complete is 184.0 / 281.7 ms. Includes scheduling/queued work, excludes host and display scanout. All modes drain held input, release stably and drop no steps. Simulation stays 10 Hz pending a defined timing/retuning goal. |
| O11 | Compile only Z80 ray-cache C adapter with speed settings; link in isolated output tree and run actual game. | Rejected: COM grows 12 bytes and normal walk/turn/warm samples each slow by 0.2 ms versus selected. Shipping build keeps size settings; control/loader settings never changed. Experiment script retains reproducibility. |
| O12 | Measure 80/40/40R in every controlled scene and recheck mode/help transitions and exact row contract. | Explicit modes and full HUD retained. No automatic quality change introduced. Subsequent physical spawn-scene tests measure a 40R render benefit with limited paced benefit; scanline preference remains a user choice. |
| O13 | Separate cold/cached title, help, help-return and one-time 40R entry timing. | Cold/cached title: 1,302.7/818.9 ms (6502), 2,472.0/1,616.0 ms (Z80). Help-return: 598.1/1,347.4 ms. These include command delivery and existing drawing/loading. Idle viewport writes remain zero; paused changes defer the clear and normal play does not read SD. No extra title cache added under the memory limit. |
| O14 | Added valid-floor open-room, near-wall and five-actor probes: three fresh turns per scene/mode/CPU, plus existing held input/combat/terminal matrix. | Maximum sampled 80-ray five-actor update: 130.6 / 282.8 ms; 40R: 99.9 / 218.2 ms. These are sample maxima, not guaranteed worst cases. No backlog/starvation or global worst-case bound is claimed. |

## Validation and memory

`scripts/test/test_raycast.ps1 -Guest -Faults` passes on both CPUs. It includes
independent arithmetic, map, full-angle cached/fused ray, traversal, projection,
wall/foreground and order fixtures; native/reference full/half transport;
source-page crossing and untouched VRAM/record guards; complete guest lifecycle,
settings, held input/release, combat, attacked/shot audio, terminal states and
missing/corrupt modules. Native sparse fills are checked against frozen full
composition for every tested even row, including clipped/odd endpoints.
Additional portable C foreground/full-wall/half-wall fixtures also pass on both
CPUs. The combined C wall test exceeded its simulator cycle budget with no
assertion; splitting full and sampled modes preserves the coverage and passes
each bounded run (`c-fills.log`, `c-wall-shards.log`).

The same reset pose produces identical normal viewport hashes across both
snapshots and CPUs. Full guest mode/help checks require the 40R even rows to
match normal 40-ray output and the odd rows to remain `$11`.
Held streams produce 19–20 turns in two seconds, drained queues and zero drops.
6502 observed software stack use remains 189 bytes, leaving 323 bytes above
the `$7D00` gate; Z80 minimum SP remains `$8185`, 389 bytes above `$8000`.
6502 engine end remains `$25FB`; Z80 engine end remains `$2153`.
COM sizes are 19,239 / 17,335 bytes. No stack gate or memory window was enlarged.

Logs are under `output/logs/raycast-inventory-*`: `validation.log`, per-build/
mode/CPU `timing.log` and `scenes.log`, `compiler-z80-timing.log`, and physical
console transcripts/JSON. Profiling call scopes span broader input/wait windows;
do not divide their totals by the pose-to-frame timer.

## Reproduction and hardware handoff

Build with `make -o system_6502 -o system_z80 app_6502_RAYCAST app_z80_RAYCAST`,
then `scripts/build/stage_raycast.ps1`. `scripts/performance/profile_raycast_inventory.ps1 -Snapshot`
captures selected artifacts and compares 80/40/40R with the saved
`output/tests/raycast-inventory/baseline/<cpu>` snapshots. Add `-Scenarios` for
scene probes. Baseline images/maps were freshly built from `7dfdd51` before
editing; they are ignored artifacts, not reconstructed from arbitrary current
output. `scripts/performance/profile_raycast_compiler.ps1` isolates the rejected per-unit
experiment; `scripts/performance/report_raycast_inventory.ps1` produces the evidence CSVs.

Handoff uses `output/sd/6502/GAMES` and `output/sd/z80/GAMES`, following the
user's preference to copy the staged GAMES folder to each SD card directly.
No release/ZIP workflow is needed. Keep matching `RAYCAST.COM`, `RAYENG.OVL` and
`RAYMENU.OVL` together and launch `GAMES/RAYCAST` from root to force reload.
No ROM or SYSTEM update is required.
Restart an existing emulator to load its refreshed managed image.

For one combined hardware check: turn/walk/fire in 80 mode; press V once for 40,
twice for 40R; compare speed and scanlines, then V back to 80. Check gun/aim/actor
stability, attacked sound, pause/help return and Q cleanup. The user reports
both staged folders installed; both then passed the checked serial lifecycle
run and were left at root prompts. Physical timing
and visual/audio acceptance remain separate from console smoke checks.
`scripts/test/test_raycast_serial.ps1` is only a paced UART lifecycle smoke check,
not a visual/audio/FPS or held-SNES acceptance test.
