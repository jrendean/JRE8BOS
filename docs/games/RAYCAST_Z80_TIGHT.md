# RAYCAST Z80 code recovery and frame ray setup

2026-12-09. Continued immediately after the installed
[actor/row batch](RAYCAST_Z80_ROWS.md) passed COM4: 163.50/146.84 ms fixed render
time, 20/22 paced pictures, no drops and root return. This next combined build
is installed and validated on COM4 after the user copied the staged GAMES folder.

## Retained implementation

**Common setup:** dense RAM fills now split the count once before selecting
in-page/crossing stores. The endpoint carry survives restoring the ink byte.
Variable paired transfers likewise split the count once before selecting
full/even source stepping. The linked combination recovers 25 bytes, with the
same executed operations and essentially unchanged timing. No scratch RAM,
peripheral policy or source/work-record contract changes.

**Exact packed actor terms:** keep the 113-byte body table, but replace the
113-byte chest table with fifteen correction bytes. For supported height h,
`body=floor(h/3)` and `chest=body+floor(body/4)+correction`, where correction is
one exact bit for each height. The data saves 98 bytes; decoding code consumes
49, leaving 49 bytes net recovery in the isolated candidate. It costs roughly
0.14 ms/picture in the fixed sequence. This is a deliberate code/time tradeoff
inside a faster combined selection, not an independent speed claim. Both full
and packed C representations remain selectable and independently checked.

**Paired camera multiply:** the existing eight-step high-product leaf executes
two exact steps per branch. Four DJNZ branches replace eight, costing six code
bytes and no RAM. Zero/full magnitudes and every 8-bit camera value retain their
exact result. No division, precision or direction approximation is introduced.

**Frame angle setup:** the C adapter checks the camera angle once at frame start,
selecting sine/cosine and invalidating angle-only terms when necessary. The
ready-ray C adapter then reads live position/map data and maintains the same
callback-free cast cache-pointer lifetime. Column checkpoints queue input;
they do not mutate the frame camera. Changing angle requires begin again.
The ordinary rc_ray API is retained for independent callers/tests; the shipping
renderer calls begin/ready directly. Unsupported cache configurations are
rejected by the make option gate. This C change saves another five bytes and
about 0.75 ms/picture in the isolated fixed sequence.

## Measurements

Mean fixed-render milliseconds/picture at emulated 10 MHz:

| Frozen candidate | 40 | 40R | Game COM bytes |
| --- | ---: | ---: | ---: |
| Installed actor/row baseline | 163.68 | 146.52 | 19062 |
| Common setup only | 163.68 | 146.52 | 19037 |
| Above + packed actor terms | 163.82 | 146.66 | 18988 |
| Common setup + paired product | 163.28 | 146.12 | 19043 |
| Common setup + pack + paired product | 163.43 | 146.27 | 18994 |
| Common setup + frame angle selection | 162.93 | 145.77 | 19032 |
| Selected, all four | 162.68 | 145.52 | 18989 |

The selected fixed-render gain is about 0.6%/0.7%. Paced trials still complete
20/22 pictures for 32 commands with no drops and matching final pose/health.
Normal 80-mode warm walking improves from 177.8 to 176.4 ms. All nine scene
maxima improve, approximately 0.5..2.6%: open-room maxima are 171.8/143.6/129.2 ms
in 80/40/40R, and near-wall maxima are 88.2/64.0/61.7 ms. These are bounded
emulator workloads, not a general input-latency or physical FPS claim. Recent
COM4 agreement supports screening. The selected build now passes all eight
physical trials: fixed render means are 162.49/145.24 ms versus 163.50/146.84 ms,
about 0.6%/1.1% faster. It retains 20/22 paced pictures and zero drops, with
matching final pose/health and a root-prompt return. The selected fixed windows
agree with the 10 MHz emulator within about 0.21%, including UART timing noise.

## Validation and memory

The actual production camera product matches independent wide multiplication
for all 65792 magnitude/camera combinations (0..256 by 0..255). Both actor
representations match independent division for every supported height. Native
dense/even fill probes cover all lengths and page-boundary cases; paired row
transfer probes retain exact address/data/order, clipping, source crossings,
full-column interleaving and DATA1 restoration.

The frame-batch oracle checks all 128 angles across three rooms, with position
fractions and live door content changing within each batch, warm repeats,
cache-pointer cleanup and the ordinary API. Its original combined run exceeded
the cycle limit without an assertion; two parity shards each pass within the
unchanged two-billion-cycle fixture ceiling. Together they check 61440 ready
rays plus 384 ordinary calls against frozen C. Earlier unchanged fraction,
height and traversal evidence is reused rather than rerun as unrelated work.

Full Z80 gameplay/audio/controls/cached restart/cancellation/cleanup, both module
failure cases, all eight benchmark trials and all scene modes pass. The existing
read-only column oracle still checks full VRAM stripes, unchanged source bytes,
IX/IY and the alternate bank at raw transport return. The normal viewport hash
remains `3D69486E93166C796E7DA240282FA6041B928412D950FFD91918B4B025EF5D1B`.

Game/benchmark COM sizes are **18989/19021 bytes**, recovering **73 bytes** each.
Initialized-image headroom increases from 138/106 to **211/179 bytes**. Frontend
BSS still ends at `$7D72`, benchmark at `$7D74`; game headroom below its BSS gate
remains 142 bytes. Minimum observed SP stays `$8185` in the game and `$818E` in
the benchmark. Both OVLs and all 6502 files remain identical; engine headroom is
still 942 bytes. No ABI, memory gate, stack reserve, quality or simulation change.

The profiler now also attributes ready/begin rays and variable transport/setup;
its watch list grows from 18 to 22 entries. Historical phase costs are not
regenerated or compared as though the instrumentation were unchanged. Target
cycle counters and device models are unchanged.

[Timing](RAYCAST_Z80_TIGHT_TIMING.csv), [scene maxima](RAYCAST_Z80_TIGHT_SCENES.csv),
[physical trials](RAYCAST_Z80_TIGHT_PHYSICAL.csv),
[artifact identities](RAYCAST_Z80_TIGHT_ARTIFACTS.csv) and
[source identities](RAYCAST_Z80_TIGHT_SOURCES.csv) identify the evidence.
Frozen baseline/candidates live under `output/tests/raycast-z80-tight`; its
baseline physical CSV is the installed actor/row board result. The candidate
named `selected` predates the C frame change; the final selection is `batch`.
Root/staged artifacts match `batch`. Historical runs use their saved artifacts
and then-current defaults, not arbitrary freshly rebuilt outputs.

## Reproduction and handoff

Defaults now enable `RAYCAST_Z80_SHAPE_PACK`, `RAYCAST_Z80_PRODUCT_PAIR` and
`RAYCAST_Z80_FRAME_RAYS`; `off` retains their respective previous paths. The
frame option requires the native Z80 angle-cache adapter. For new isolated
experiments, explicitly disable the other new options. Packed table generation
is in `scripts/build/generate_raycast_shapes.ps1`; the full table remains its C fallback.

Build with `make -o system_z80 app_z80_RAYCAST app_z80_RAYBENCH`, copy RAYBENCH.COM
into `output/sd/z80/GAMES`, then run `scripts/build/stage_raycast.ps1 -Machine z80`.
The passing `batch` artifacts were promoted and staged without recompilation;
make defaults were changed to select their explicit options.
`scripts/test/test_raycast.ps1` includes packed shapes, camera products and both frame
shards; `-GuestOnly -Faults -Machine z80` runs production checks. Profile with
`-Root output/tests/raycast-z80-tight -LogPrefix raycast-z80-tight`; use frozen
`batch` for the final comparison. `scripts/performance/report_raycast_z80_tight.ps1` verifies
root/staged identities and regenerates the evidence CSVs.

Copy `output/sd/z80/GAMES`, including RAYCAST.COM and RAYBENCH.COM, to Z80 and
leave COM4 at root for the automatic comparison. No 6502 update or ZIP is needed.

That handoff is complete. Frozen physical evidence is
`output/tests/raycast-z80-tight/selected-physical.{csv,txt}`; regenerate its CSV
with `scripts/performance/report_raycast_z80_tight.ps1 -IncludePhysical`. No further update
is needed for this selection.
