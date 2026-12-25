# RAYCAST Z80 projection and page-fill batch

2026-12-09. Installed and validated on COM4 after the
[height/math batch](RAYCAST_Z80_HEIGHT.md). The user copied the combined Z80
GAMES folder; all eight physical trials pass and the board returns to root.
The 6502 files are unchanged.

The retained changes are a native six-bit signed projection ratio, a page-aligned
engine column buffer, and shared dense/even RAM fill leaves. The ratio retains
the C saturation and 16-bit wrap behavior. It uses no scratch RAM and preserves
IX/IY. Two parity shards check every side pattern at three depths and every depth
at eight boundary sides against frozen C, plus independent wide arithmetic in
the positive projection domain. The portable implementation remains selectable
with `RAYCAST_Z80_RATIO=c`.

The engine reserves 399 bytes for its 144-byte column so the link-time expression
can round the final storage address upward to a page boundary. This costs 255
auxiliary BSS bytes, with no frontend BSS growth. Relocatable-section ALIGN alone
did not align the final address and was rejected by the build assertion. The
selected buffer is at `$2100`, wholly within engine-owned BSS; the build checks
alignment and ownership. `RAYCAST_Z80_PAGE_COLUMN=off` retains the former layout.
The API revision remains 8; its existing column pointer carries the new address.

Dense and even-row fill leaves select INC L only when the complete span endpoint
stays within the page. Crossings and endpoints exactly at a page boundary keep
INC HL. Callers clip/count-check spans first; the internal contract is 1..144
bytes. Both return the original exclusive endpoint. The 40R helper leaves odd
source slots untouched. They perform no I/O, callbacks, stack redirection or
interrupt changes. C still owns renderer policy and VERA setup. The shared dense
helper alone slightly regressed 40 mode; it is retained as part of the measured
aligned combination, not described as an independent gain.

Mean fixed render time at emulated 10 MHz, 32 pictures per trial:

| Candidate | 40 | 40R |
| --- | ---: | ---: |
| Installed height/math baseline | 174.72 ms | 156.94 ms |
| Native ratio only | 174.53 ms | 156.75 ms |
| Shared dense fill plus native ratio, unaligned | 174.68 ms | 156.74 ms |
| Above plus aligned buffer | 172.72 ms | 156.75 ms |
| Selected, including faster even fills | 172.29 ms | 154.86 ms |

The combined fixed-sequence gain is about 1.4%/1.3%. Paced trials retain 19/21
pictures for the same 32 commands, zero drops, the same final poses and health.
Their total time improves about 0.8%/1.0%; this does not establish a general
input-to-picture latency gain. All nine scene maxima improve: approximately
0.3..2.2%, including the crowded actor scene. The normal 80-mode walking sample
falls from 183.5 to 181.1 ms. There is no quality, input-rate or simulation change.

Recent physical fixed-render windows for the preceding baseline were within
roughly 0.4% of the 10 MHz emulator measurements. That supports using the same
emulator and workload for screening these small changes. It does not certify all
peripherals, instruction paths or paced-input latency. No emulator device or
clock model was changed to fit these results.

The installed selection's COM4 comparison confirms a small improvement:

| Physical measurement, mean of two trials | Before | Selected |
| --- | ---: | ---: |
| 40 fixed render, ms/picture | 174.49 | 172.69 |
| 40R fixed render, ms/picture | 156.90 | 155.04 |
| 40 paced 32-command window, ms | 3495.16 | 3469.84 |
| 40R paced 32-command window, ms | 3474.02 | 3425.04 |

Fixed render time improves about 1.0%/1.2%; finite paced windows improve about
0.7%/1.4%, retaining 19/21 pictures and zero drops. Final angle/health match.
Selected fixed-render measurements are within about 0.24% of the corresponding
10 MHz emulator means. UART marker receipt includes 5 ms host polling and
scheduling/transmission uncertainty; these are bounded workload measurements,
not a general instruction/peripheral accuracy or input-latency certification.

Validation passes: exhaustive ratio shards; fused all-angle/game checks; frozen
wall/foreground raster and guard checks; direct production fill probes for every
length at ten page offsets, both parities, returned endpoints and all surrounding
storage; full Z80 gameplay, audio/control/restart/cleanup and module-failure tests;
all eight board-benchmark trials and all three scene modes. The normal viewport
hash remains `3D69486E93166C796E7DA240282FA6041B928412D950FFD91918B4B025EF5D1B`.
Minimum full-game SP remains `$8185`; benchmark SP remains `$818E`. Frontend BSS
ends at `$7D6D` (147 bytes below its gate); engine BSS ends at `$2252`, leaving
942 bytes below `$2600`. COM sizes are 17682/17714 bytes for game/benchmark,
75 bytes more than the preceding installed build. RAYMENU is unchanged.

[Timing](RAYCAST_Z80_BATCH_TIMING.csv), [scene maxima](RAYCAST_Z80_BATCH_SCENES.csv),
[physical trials](RAYCAST_Z80_BATCH_PHYSICAL.csv),
[frozen artifact identities](RAYCAST_Z80_BATCH_ARTIFACTS.csv) and
[selected source identities](RAYCAST_Z80_BATCH_SOURCES.csv) identify the evidence.
Snapshots are under `output/tests/raycast-z80-batch`; the baseline physical CSV
is preserved there. Intermediate snapshots are historical, not reconstructed
by building today's defaults. Selected root/staged artifacts match `page-fills`.

Reproduce the selected build with
`make -o system_z80 app_z80_RAYCAST app_z80_RAYBENCH`; copy RAYBENCH.COM into
`output/sd/z80/GAMES`, then run `scripts/build/stage_raycast.ps1 -Machine z80`.
`scripts/test/test_raycast.ps1` includes the new ratio/fill fixtures;
`-GuestOnly -Faults -Machine z80` runs production gameplay and module-fault checks.
Use `scripts/performance/profile_raycast_z80_next.ps1` with
`-Root output/tests/raycast-z80-batch -LogPrefix raycast-z80-batch`; `-Frozen`
uses saved binaries, `-Scenarios` probes scenes, and `-NoCost` screens with the
same cycle/pixel/stack checks without per-instruction phase attribution.
`scripts/performance/report_raycast_z80_batch.ps1 -IncludePhysical` regenerates these CSVs
after verifying selected/staged identities. The selected physical CSV/transcript
are frozen as `output/tests/raycast-z80-batch/selected-physical.{csv,txt}`.

Handoff completed: the user copied the whole `output/sd/z80/GAMES` folder,
including RAYCAST.COM, RAYBENCH.COM and RAYENG.OVL.
`scripts/performance/profile_raycast_boards.ps1 -Machine z80` passed and left COM4 at root.
No further SD update is needed for this batch; no ZIP was created.
