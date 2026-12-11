# RAYCAST remaining optimization inventory

Checkpoint: 2026-12-08, private package revision 7. The current implementation,
validation and artifact identities are in [RAYCAST_RESPONSIVE](RAYCAST_RESPONSIVE.md).
The user's latest request is to save/commit this state after enumerating the
remaining optimization work. The user subsequently authorized starting all
fourteen areas on 2026-12-09; the [first pass](RAYCAST_INVENTORY_PASS.md) records
implemented changes, rejected experiments and remaining checks. The entries
below preserve the checkpoint's opportunities and limits, not completed-gain
claims. Project priorities remain solely
in [NEXT_WORK](../NEXT_WORK.md); IDs below are stable references, not a second queue.

## Saved baseline and unresolved acceptance

Current follow-up, 2026-12-09: all fourteen checkpoint areas received a first
investigation; the tables below retain historical checkpoint evidence. The
[page-fill batch](RAYCAST_Z80_BATCH.md) is installed and physically measured.
The newer [traversal/seam/reciprocal batch](RAYCAST_Z80_CORE.md) is installed and validated on COM4. These areas
are continuing investigations, not fourteen unimplemented patches. Actor
preparation, changed-row transfers and code/RAM recovery remain candidates;
presentation scheduling and quality modes have separate behavior contracts.
Current priorities and acceptance belong to [NEXT_WORK](../NEXT_WORK.md).
The subsequent [actor/bounded-row batch](RAYCAST_Z80_ROWS.md) is installed and
validated on COM4. It records actor preparation,
short-band transfers, code sharing, measured regressions and the accepted limit;
these are further passes through O02/O07/O08/O09/O11 rather than new untracked
areas. Its frontend initialized-image headroom was 138/106 bytes (game/benchmark).
The [code/frame-ray batch](RAYCAST_Z80_TIGHT.md) is installed and validated on
COM4 at 162.49/145.24 ms fixed rendering, with no drops and root return. It
recovered 73 bytes. The [dispatch/transfer batch](RAYCAST_Z80_DISPATCH.md) is installed
and physically validated: 158.76/142.34 ms fixed rendering, about 2.3%/2.0%
faster than its predecessor, 21/23 paced pictures, zero drops and root return.
The [foreground/cast setup batch](RAYCAST_Z80_SETUP.md) is installed
and physically validated on COM4 at 157.25/140.88 ms fixed work, 21/23 paced
pictures, zero drops and root return.
The [combined CPU pass](RAYCAST_PORTABLE_BATCH.md), 2026-12-10, is
installed and passes the automatic comparison on COM3/COM4. Physical fixed
40/40R means are 85.57/76.08 ms on 6502 and 148.01/131.58 ms on Z80, within
0.6% of the unchanged emulator profiles. Both boards have zero drops, matching
pose/health and root return. Paced pictures are 32/32 on 6502 and 23/25 on Z80;
the emulator's Z80 40 count is 22, so paced behavior remains a separate result.
Emulator fixed-work gains are 4.2%/6.0% on 6502 and 5.6%/6.4% on Z80; all nine
scene maxima improve on each CPU. Pixels and overlays remain identical. Portable
and native changes were trialled across CPUs, with slower/oversized experiments
rejected and coupled assembly grouped behind independent backend guards.
The 6502 leaves one byte before its 512-byte stack reserve; Z80 benchmark image
headroom is 77 bytes. Further additions require space recovery. No further SD
update or hardware repeat is pending for this selection.


Both CPU model, native/reference transport, full guest and module-failure suites
pass. Normal viewport pixels match the preceding package. Held input/release,
audio, pause/help, mode transitions and cleanup pass in 80, 40 and 40R modes.
The revision-7 physical turn/center-response and 40R speed/quality comparison
remains pending; do not treat emulator cycles as measured board timings.

| Controlled emulated sample, 10 MHz | 65C02 | Z80 |
| --- | ---: | ---: |
| Normal 80-ray movement, complete update | 99.2 ms | 212.1 ms |
| Normal 80-ray fresh angle, complete update | 114.7 ms | 244.6 ms |
| Normal 80-ray fresh angle, center columns complete | 15.8 ms | 26.9 ms |
| Responsive 40R movement, complete update | 79.0 ms | 167.8 ms |
| Responsive 40R fresh angle, complete update | 86.8 ms | 187.4 ms |

Timers start after the pose change is observed. Command/sample wait and display
scanout are excluded. These are individual controlled updates, not average FPS,
worst-case gameplay guarantees or end-to-end input latency.

65C02 frontend ends at `$7CF8`, leaving **8 bytes** before the `$7D00` release
gate and 520 bytes to its stack top. Its engine ends at `$25FB`, with **5 bytes**
left in the low window. Z80 BSS ends at `$7D74`, 140 bytes below `$7E00`; its
engine ends at `$2153`. Further unrolling/tables need a size budget before code
is added. The required 512-byte 65C02 stack reserve must remain.

## Current disposition

The 2026-12-10 [remaining performance/memory pass](RAYCAST_FINISH.md) reviews
all fourteen areas below. Its software checks and the combined COM3/COM4 physical gate pass. The report owns the
current selections, rejected experiments, memory margins and input-rate limit.
No further implementation candidate is selected from this pass. The table
below remains a historical opportunity inventory, not fourteen unfinished
patches or a promise of unbounded optimization before polish/levels.

## Historical candidates

| ID | Area | Work still worth investigating | Evidence/acceptance needed |
| --- | --- | --- | --- |
| O01 | Physical characterization | Measure held walking, fresh turns and center response on both boards in all three modes; judge progressive center-out drawing and the scanline tradeoff. | Short revision-7 comparison first. Keep perceived smoothness, numerical timing and emulator accuracy separate. No emulator/device work is implied. |
| O02 | Code and RAM headroom | Inspect linked units, C call adapters, repeated state, scratch lifetimes and unroll size. Recover frontend/engine space before larger tables or new native routines. | Before/after maps, COM/BSS sizes and actual stack use on each CPU. Preserve low-window, boot-vector and stack gates; recover space rather than enlarging them. |
| O03 | Cold-angle cache/setup | Reduce cache invalidation work, consider clearing only validity terms, and investigate exact reciprocal reuse across neighboring rays/angles. Direction setup is native already; cache misses still divide. | Fresh-turn and warm-walk comparisons together. Position, map, door and hit results must remain live. Generation tags/tables have extra memory cost; approximation needs a separately stated visual contract. |
| O04 | Reciprocal arithmetic | Revisit bounded/common denominators, small-axis fast paths or compact exact tables after memory recovery. Compare C and native implementations per CPU. | The earlier Z80 native divider lost to C; do not re-enable it based on isolated instruction counts. Exhaustive reciprocal tests plus real cold/warm frames are required. |
| O05 | Grid traversal and texture math | Profile grid indexing, pointer stepping, bounds/material checks and remaining sign/product work inside fused casts. Consider common-case specializations with a correct generic fallback. | Keep tie order, zero/tiny axes, map exits, the 32-step bound and raw-distance texture behavior. Full-width arithmetic/oracle checks and whole-game gain must justify extra code. |
| O06 | Actual 72-row composition | 40R currently composes 144 RAM rows and transfers only the 72 even rows. Build only the sampled wall/foreground spans, or fuse their work where adapters dominate. | Exact comparison against decimated normal 40-ray output, including odd span endpoints, seams, thin features, clipping, occlusion, gun/flash/crosshair and output guards. Budget new work-record ABI/code before implementation. |
| O07 | Wall/foreground preparation | Separate projection, bounds invalidation, sorting/memcmp, wall fills and actor composition within the current broad profile scopes. Reuse only geometry/material spans that remain valid. | Representative moving/turning scenes with all visible actors, pickups and overlapping feedback. Preserve old/new dirty bounds, removal/occlusion, hit-flash lifetime and opaque RAM composition. Do not repeat already implemented per-frame actor projection as new work. |
| O08 | VERA transfer volume | Investigate changed row runs or column subspans instead of rewriting every row of a dirty column. Paired DATA0/DATA1 transport and 40R's halved write count are already implemented. | Compare full viewport bytes and transient writes, including actor disappearance and overlays. A full previous framebuffer does not fit current RAM. Extra metadata/setup may cost more than the saved writes. |
| O09 | VERA address/setup overhead | Profile shared C setup and C/assembly call boundaries, especially on Z80. Consider a bounded batch transport after checking all intervening callbacks and register ownership. | Keep shared CTRL/bank/increment policy, DATA1 restoration and unindexed 65C02 MMIO. Do not assume CTRL/address state survives input, audio or SDK calls without proving ownership. Further unrolling must earn its ROM cost. |
| O10 | Input-to-picture latency and pacing | Measure sampling delay, queued commands, model time, time to center and time to completed edges separately. Investigate scheduling or presentation changes only against a defined timing goal. | Retain one event consumer, bounded work and stable release. Simulation is currently 10 Hz. Raising it changes movement/combat timing unless retuned; restarting slow frames on every input can starve edges. Center-first drawing alone does not close this work. |
| O11 | Compiler and ABI tuning | Inspect generated code and test optimization choices per rendering unit. Review argument passing, byte/word promotion, scratch use and avoidable spills. | Keep control/loader units at proven settings unless their full input/fault suites pass. The global Z80 speed profile previously lost held SNES input and was rejected. Preserve IX/IY, regbank, C interfaces and the installed compiler's calling conventions. |
| O12 | Quality/performance modes | Tune 40R's scanline presentation or investigate other viewport resolutions/scaling after board feedback. An adaptive mode would need hysteresis and bounded transition cost. | Preserve explicit user choice, full-resolution HUD and normal modes. Global VERA scaling also affects UI layout; it is not a free viewport-only change. Do not silently reduce quality or clear the viewport repeatedly during ordinary movement. |
| O13 | Scene transitions and HUD | Profile cold/cached startup, title/help, mode entry's one-time clear, text/settings and minimap updates separately from steady rendering. Reuse immutable work only where ownership permits it. | Retain cancellation, checked module loading, matching COM/OVLs, help-state restoration and no SD reads during normal play. Do not trade responsive input for long uninterrupted fills or redraw unchanged HUD regions. |
| O14 | Combined worst-case coverage | Add phase/detail measurements for open rooms, near walls, multiple projected actors, held turn/strafe/fire, attack feedback and terminal transitions when choosing a new optimization. | Report tail/worst-case latency and command backlog, not only the current initial-room sample. Reuse passing checks for unchanged code; broaden testing when the candidate changes the relevant behavior. |

The current profile shows ray work, wall/foreground work and VERA transfers
remaining material costs. Z80 transfer and wall scopes are each around 400,000
cycles in the normal moving sample. The broad `other` scope includes preparation
and orchestration that should be split before proposing large rewrites. Scope
totals cover a wider input/wait window and must not be divided by the movement
timer as though they were one frame's exclusive percentage breakdown.

## Boundaries and rejected shortcuts

- Keep C references and independent frozen oracles. A helper that wins alone
  may lose once C work-record/argument setup is included; this already happened
  with the earlier standalone Z80 DDA leaf.
- Do not repeat global compiler-speed changes, add blanket assembly, or expand
  unrolled code without measured gain and memory headroom. Numeric tests alone
  did not catch the earlier compiler-induced held-input loss.
- Do not reduce the stack reserve, use unowned low RAM/boot vectors, depend on
  disconnected IRQs, or change CPU clocks, VERA firmware or the paused emulator
  as part of a routine game optimization. Such changes need separate scope.
- Music, richer enemy behavior, new levels, WAD/Doom compatibility, mouse look,
  save games and campaigns are feature projects, not unfinished optimizations
  in this checkpoint. Reserve future CPU/memory budget when selecting them.

## Checkpoint contents and future comparison

The commit stores current sources, native helpers, C references, fixtures,
build/staging scripts, screenshots, reports and CSV identities. Generated COMs,
ZIP packages, maps, ROM/SD images, logs and frozen intermediate experiments stay
under ignored `output/`, following repository convention. A fresh checkout can
build and test the current game; historical profiling scripts additionally need
their named frozen baseline folders, which are not reconstructed by this commit.

Before the next implementation, make a fresh identified baseline, choose a
bounded candidate from NEXT_WORK, state its memory/timing budget, and keep only
measured gains. Preserve this checkpoint's report/CSV identities rather than
rewriting old measurements with new binaries.
