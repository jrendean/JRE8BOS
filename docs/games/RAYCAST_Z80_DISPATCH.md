# RAYCAST Z80 dispatch and transfer batch

2026-12-09. The preceding [code/frame-ray selection](RAYCAST_Z80_TIGHT.md)
passed COM4 validation: 162.49/145.24 ms per fixed picture in 40/40R,
20/22 paced pictures, no dropped commands and return to the root prompt.
This follow-up is installed and physically validated on COM4.

## Selected changes

Three independently measured helpers are combined in the `final` selection:

- Fixed-register VERA ISR reads and acknowledgements use an eight-byte native
  transport helper. C retains status tests, acknowledgement masks, video/audio
  counting and sampler policy. CTRL, address registers and interrupt configuration
  remain untouched. Generic and fixed-register C references remain available.
- A native C-callable ready-ray adapter loads the cached vector and calls the
  existing setup/cast kernels. It keeps the ordinary argument ABI, restores its
  own stack and clears the temporary cache pointer after every cast. C still owns
  frame-angle selection; each cast observes live position and map state. The
  optimized adapter is 78 bytes versus 86 for the C adapter; the initial indexed
  native experiment used 88 bytes and was superseded.
- Paired column writers use OUTI for DATA1 after the ordinary DATA0 write.
  Full and partial writers retain their existing group-count interface and exact
  byte/address order. OUTI rereads the same source byte: the documented source
  contract is ordinary RAM held unchanged until return. Arbitrary source page
  crossings remain supported. The direct writer and C reference are retained.

No simulation, quality, ROM, firmware, emulator device model or clock changes
are part of this batch. Both overlays and the 6502 game files are byte-identical
to the baseline.

## Measurements

Emulator at 10 MHz; fixed-picture means from two trials per mode. These are work
times, not physical FPS or end-to-end input latency.

| Selection | 40 ms/picture | 40R ms/picture | Game bytes |
| --- | ---: | ---: | ---: |
| Installed baseline | 162.677 | 145.519 | 18989 |
| Fixed ISR, C transport | 161.055 | 143.914 | 18993 |
| Fixed ISR, native transport | 160.489 | 143.351 | 18990 |
| Initial native ready adapter | 162.370 | 145.209 | 18991 |
| Initial ready + native ISR | 160.180 | 143.042 | 18992 |
| OUTI only | 161.334 | 144.977 | 18989 |
| Initial three-helper combination | 158.839 | 142.503 | 18992 |
| Optimized ready adapter only | 162.134 | 144.969 | 18981 |
| Final combination | 158.600 | 142.264 | 18982 |

The selected combination improves fixed work by about **2.5%/2.2%**. The real
sampler completes 21/23 paced pictures for the same 32 commands, versus 20/22,
with no drops and matching pose/health. Completing that extra picture makes the
finite paced sequence longer (3494.9/3441.1 ms versus 3436.8/3368.7 ms); this is
not evidence of lower command latency. Warm 80-column walking falls from 176.4
to 171.9 ms. All nine scene maxima improve, by roughly 1.8..4.4%.

Direct full/half paired transport fixtures take 547000/371000 cycles; OUTI takes
533000/365000 for the same 23040/11520 writes. These fixture counters are
quantized to 1000 cycles. Partial OUTI fixtures pass with 52548/26230 writes.

Game/benchmark sizes are **18982/19014 bytes**, seven bytes smaller overall,
leaving 218/186 bytes before the 19200-byte initialized-image limit. No RAM is
added. BSS and engine placement remain unchanged; engine headroom is 942 bytes.
Observed production/benchmark stack minima remain 8185/818E hex.

## Validation and evidence

Both ready-ray parity shards pass against the independent C reference, covering
all 128 angles across three rooms, warm caches, fractional positions and live
door changes: 61440 ready casts plus 384 ordinary calls. Fixed-register C and
native fixtures check ISR masks and confirm unchanged CTRL, addresses, IER and
line configuration. Four full/half/partial OUTI fixtures check complete VRAM,
address/data order, counts, clipping, page crossings and DATA1 restoration.

Production gameplay and fault checks pass: combat, attacked/shot audio, held
input and release, help/pause, doors/keys, health/end states, cached restart,
cancellation and module-failure cleanup. Production and benchmark runs verify
8134/18080 column returns against full-column pixels, immutable source data and
preserved registers. All scene probes pass. The normal viewport SHA256 remains
`3D69486E93166C796E7DA240282FA6041B928412D950FFD91918B4B025EF5D1B`.

Evidence: [timings](RAYCAST_Z80_DISPATCH_TIMING.csv),
[scenes](RAYCAST_Z80_DISPATCH_SCENES.csv),
[artifacts](RAYCAST_Z80_DISPATCH_ARTIFACTS.csv),
[source identities](RAYCAST_Z80_DISPATCH_SOURCES.csv).
Frozen builds live under `output/tests/raycast-z80-dispatch`; logs use
`output/logs/raycast-z80-dispatch-*`. `final` is the selected combination;
`batch` retains the initial indexed adapter. Baseline physical evidence is the
installed code/frame-ray board result.

## Reproduction and handoff

Make defaults now select `RAYCAST_Z80_READY=native`,
`RAYCAST_Z80_CLOCK=native` and `RAYCAST_Z80_STREAM=outi`. References are
`READY=c`, `CLOCK=generic` or `c`, and `STREAM=direct`. Native ready requires
frame-ray caching; OUTI requires paired columns. Other experiment defaults
must be held fixed when isolating one change.

Build with `make -o system_z80 app_z80_RAYCAST app_z80_RAYBENCH`, copy
RAYBENCH.COM into `output/sd/z80/GAMES`, and run
`scripts/build/stage_raycast.ps1 -Machine z80`. The tested frozen final artifacts
were promoted without recompilation. `scripts/performance/report_raycast_z80_dispatch.ps1`
checks selected/staged identities and regenerates the evidence CSVs.
`scripts/test/test_raycast.ps1` includes both C/native ready-ray shards, ISR
references and OUTI fixtures; `-GuestOnly -Faults -Machine z80` checks production.

The combined Z80 GAMES handoff is complete. COM4 confirms 158.76/142.34 ms
fixed-picture means,
about 2.3%/2.0% faster than the preceding installed build. Paced runs complete
21/23 pictures with zero drops and root-prompt return. Emulator means differ
from these board means by about 0.1%; broader device accuracy and input latency
remain separate claims. Frozen UART/CSV evidence is under
`output/tests/raycast-z80-dispatch/selected-physical.{txt,csv}`; the
[physical trials](RAYCAST_Z80_DISPATCH_PHYSICAL.csv) record both builds.
