# VERA behavioral references and translated audio tables

Reference repository: https://github.com/jburks/vera-module
Pinned rev4-clean commit: `65bd5378df14f63354c74bbf189820299debd834`.
This source baseline is not confirmation of the purchased module's firmware.

The emulator's video and audio models are C implementations based on the rev4
programmer's reference and RTL. `src/devices/audio.c` translates the PSG and PCM
volume lookup tables and sample-level waveform/mixing rules. These portions
are derived from Frank van den Hoef's MIT-licensed VERA source, copyright 2022.
Retain [LICENSE](LICENSE), this attribution and the source notice in packaged
emulator distributions. This is not an X16 emulator import. Normal builds
use local code and do not download any upstream source.

| Referenced file | SHA-256 of upstream bytes |
| --- | --- |
| `fpga/source/audio/psg.v` | `dfc97e55dc06d2d5d22fd92451d24bca7e8dcfd1d7eb1aaf02160823a9db4b7c` |
| `fpga/source/audio/pcm.v` | `9afa5eaf1d6d8b9b86a3084971f97171d109821189383ca313898ac704ff954d` |
| `fpga/source/audio/audio.v` | `ad8520e30b9dba0c4d8317109dc49d239330b894ab83a12478b204267afe20f3` |
| `LICENSE` | `85eb364d52c3eef12f4ae0bd61970dbd415f411f1bc3acb4acc63c77638be15e` |

This is a functional sample-level implementation. FPGA pipeline latency,
subsample register changes, noise sampling phase within the 512-clock frame,
FIFO edge/partial-frame timing, analog output and exact installed revision
remain unverified. Noise is deterministic but does not yet claim bit-exact
agreement with the FPGA. Video is a snapshot of current registers/VRAM, without
fetch arbitration, raster effects, collisions or analog/interlaced output.
