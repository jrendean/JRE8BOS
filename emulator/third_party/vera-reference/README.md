# VERA behavioral references and translated audio tables

Reference repository: https://github.com/jburks/vera-module
Pinned rev4-clean commit: `65bd5378df14f63354c74bbf189820299debd834`.
This source baseline is not confirmation of the purchased module's firmware.

The emulator's video and audio models are C implementations based on the rev4
programmer's reference and RTL. `src/devices/audio.c` translates the PSG and PCM
volume lookup tables and sample-level waveform/mixing rules. `vera.c` and
`video.c` implement raster/register and sprite depth/collision rules. These portions
are derived from Frank van den Hoef's MIT-licensed VERA source, copyright 2022.
Retain [LICENSE](LICENSE), this attribution and the source notice in packaged
emulator distributions. This is not an X16 emulator import. Normal builds
use local code and do not download any upstream source.

The R48 address/FX engine in `src/devices/fx.c` additionally adapts the registered
rules in `addr_data.v`, `mult_accum.v` and `vram_if.v` from `r47_p1` commit
`9e05b13db19a6ffa143d12c4458c8ce7c531bfeb`. The same MIT copyright/notice
applies; the address/FX module's upstream author is `mooinglemur`.
[Exact files, hashes, changes and independent oracle](../../docs/FX_RTL.md).

The R48 audio and layer-renderer adaptations use that same revision and MIT
notice. Their independent reproduction scripts verify these upstream SHA-256
values before executing the retained benches:

| R48 file | SHA-256 |
| --- | --- |
| `audio/audio.v` | `39c86fa6bf6531455a42880cc1d36a316518908003af6c7e9ff39704d3ef77df` |
| `audio/psg.v` | `f5c07182bb5c3f1af2c952c8a709f203d911bf8bc82897ed1dac66a0427b7110` |
| `audio/pcm.v` | `46046683491b8b264e63ad069c85c30157f3de1ec773a9af3a51393c2af43b29` |
| `graphics/layer_renderer.v` | `e3d94da689a6a5ed0ac0085208dd86c0c1023ab8e07c7f66a8187e88204e8325` |
| `main_ram.v` | `13038c4c500ab6d9d12b1229241f661c86e56403da615f256e5af0d0d83401bb` |

Shared FIFO, DAC interface, DPRAM and sprite modules retain their hashes below.
See [audio](../../docs/AUDIO_RTL.md) and [graphics](../../docs/GRAPHICS_RTL.md)
for adaptation details and fixture coverage. Runtime integration also adapts
the upstream address controller's registered memory bus and masked writes.
The HDL and Yosys primitive used by the fixture remain external test inputs;
only local C, the test bench and generated observations are retained.

| Referenced file | SHA-256 of upstream bytes |
| --- | --- |
| `fpga/source/audio/psg.v` | `dfc97e55dc06d2d5d22fd92451d24bca7e8dcfd1d7eb1aaf02160823a9db4b7c` |
| `fpga/source/audio/pcm.v` | `9afa5eaf1d6d8b9b86a3084971f97171d109821189383ca313898ac704ff954d` |
| `fpga/source/audio/audio.v` | `ad8520e30b9dba0c4d8317109dc49d239330b894ab83a12478b204267afe20f3` |
| `fpga/source/audio/dacif.v` | `766d2d3a16c10cf5f8b101e7e8ddb60d092d8439450639c11a53c82d217f81ed` |
| `fpga/source/audio/audio_fifo.v` | `3e47723716e837b0cbf9e6a710713c58dc452b234bee16247b07cf53b3214255` |
| `fpga/source/dpram.v` | `6b3ad6ce1c1131e63e36dccbb21f02f67d117679bf90fb7bd0a8222120c0ecc4` |
| `fpga/source/video/video_vga.v` | `d25364e72ef25fd017584b98ca7719281ca9558eed4cdaec7fda82f5522e9d3e` |
| `fpga/source/graphics/composer.v` | `b4c0fc904c05ba404be3b7306395dfa1001c2a8ef11c93cfe5f9f998f544efa0` |
| `fpga/source/graphics/sprite_renderer.v` | `33cbb1f13f6516b036ea59f1ee760637bbf92fc4106e15c1a4e21e59692268b2` |
| `fpga/source/graphics/layer_renderer.v` | `e980ec293277de523d295e9c4fec84dee17c49c27a70e3a45ee2384f9d99f083` |
| `fpga/source/graphics/layer_line_buffer.v` | `03a967eb1415bda320cd55a6f8546e23e995509a364bd60087f4cb2ea8460b3b` |
| `fpga/source/graphics/sprite_line_buffer.v` | `707d4f5c119dda3dae62cd14ca49098b89fb7cb7e013081488eb8aed6dfc12af` |
| `fpga/source/vram_if.v` | `73cef1df427d9d393d77cec48eea73f5910c4030ad549a1d4381c0fa8d18c96f` |
| `fpga/source/main_ram.v` | `ceea47eaad87aecd6c1e72d64e1130b57da353c60d72489965601d51e72290a2` |
| `fpga/source/top.v` | `b8e6865a652ec87faa491ce617ec921aa525d10395ad71cd04b44cb7d81a6e83` |
| `LICENSE` | `85eb364d52c3eef12f4ae0bd61970dbd415f411f1bc3acb4acc63c77638be15e` |

The audio model advances the registered PSG/PCM/BRAM/FIFO pipeline at 25 MHz,
including LFSR/noise history, attribute fetches, partial frames, FIFO edges and
the I2S stereo capture. An independent pinned-RTL trace checks 4096 clocks.
Analog output and exact installed revision remain open. Video presentation is still a snapshot; headless VGA
line/blank events and sprite collision accumulation now advance independently.
The layer renderer applies the bitmap palette offset to 2/4/8 bpp and uses
palette indices 0 and 1 directly in the 1bpp bitmap mode, as in the pinned RTL.
Audio FIFO reads return zero without consuming data. The high scroll registers
mask their reserved upper nibble on writes, matching the register decoder.
The PCM fetch cancels its sample when the FIFO empties, including an exact
frame-sized tail. The optional [RTL fixture](../../docs/AUDIO_RTL.md) and
offline C tests cover 36 boundary cases across all four PCM formats.
The composer has a separate early frame reset and one-line lookahead; tests
record its RTL counter phase and 40ns LINE-to-ISR delay, not an assumed 60Hz
host timer. VSYNC is latched at the end of visible line 479 even with IEN zero.
AFLOW is level-sensitive below 1024 FIFO bytes and cannot be acknowledged by
W1C. The 4096-address FIFO reserves one entry, giving 4095 usable bytes.
Sprites prefer higher depth and then lower index, with collision masks merged
only on winning writes, as in this source. The scanline renderer applies the
798-clock cutoff with a registered word acknowledgement, a renderer latch
clock and overlapping attribute search. Shared VRAM arbitration and its earlier cutoffs,
pixel-level register effects, reset
reconfiguration latency, current-field/interlaced/composite timing and exact
flashed-module parity remain open. Composite/interlaced mode writes reject
explicitly. Rev4 CTRL bits 2-6 are ignored, including newer-core version probes;
there are no FX banks or invented version bytes in this profile.
