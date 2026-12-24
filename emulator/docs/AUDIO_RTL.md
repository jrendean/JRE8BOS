# Pinned PCM RTL fixture

## R48 compatibility profile

The R48 path uses the original audio modules from the R48 candidate
`9e05b13db19a6ffa143d12c4458c8ce7c531bfeb`. Reproduce with
`bash emulator/tests/audio/run_r48.sh /path/to/fpga/source/audio`.
The runner verifies the upstream hashes before compiling. The retained
`r48-pipeline.csv` checks 4096 clocks, all 64 PSG volumes, six-bit wave/noise
signals, pulse-width inversion, PCM scaling and DAC quantization. The separate
`r48-volumes.csv` checks signed boundary samples at all 16 PCM volumes; the
RTL runner also checks all 36 FIFO boundary cases. MSVC and GCC pass the
offline `audio_pipeline_r48` gate. The existing rev4 trace remains unchanged.

The C adaptation changes volume tables, signal widths and rounding according
to that source. It does not establish analog output or prove that this
candidate source is identical to the captured 48.156.1 bitstream.

`tests/audio/test_pcm.v` drives the actual VERA rev4 PCM state machine through
36 independent FIFO boundary cases: zero through eight bytes in mono/stereo,
8/16-bit modes. It checks both scaled channels and remaining bytes. The same
input matrix is checked against the production C model in `test_presentation.c`.

With Icarus Verilog installed, from the repository root run:

```sh
bash emulator/tests/audio/run.sh /path/to/vera/fpga/source/audio
```

Use Frank van den Hoef's MIT-licensed VERA RTL at
[jburks/vera-module revision 65bd5378df14f63354c74bbf189820299debd834](https://github.com/jburks/vera-module/tree/65bd5378df14f63354c74bbf189820299debd834).
The script verifies `pcm.v` and `audio_fifo.v` against the hashes in the
[existing provenance](../third_party/vera-reference/README.md). No RTL or
simulator is bundled; normal CTest remains offline and has no HDL dependency.

Observed rev4 behavior: exhausting the FIFO during FETCH cancels the pending
sample, including when the available count exactly equals the frame size.
At least one unread byte must remain to reach DONE. The C model now matches
all 36 cases. Validation used Icarus Verilog 12.0 (Ubuntu 12.0-2build2);
the source retains its upstream notices, and no simulator binary is delivered.
The fixture does not verify I2S latency, writes during a fetch, analog output
or the installed module's unidentified bitstream. Those remain open.

## Clock-by-clock pipeline reference

The same runner now also builds `test_pipeline.v`, supplying the pinned
`audio.v`, `psg.v`, `pcm.v`, `dacif.v`, `audio_fifo.v` and `../dpram.v`.
An optional third argument selects the DPRAM file when the reference sources
are stored flat. Every file is hash-checked before compilation.

The fixture supplies 4096 25 MHz edges, all sixteen PSG attribute sets,
changes during fetches, changing PCM modes/rates, partial FIFO tails,
concurrent reads/writes and FIFO reset pulses. It records input stimuli plus
PSG BRAM/register/phase/noise/accumulator states, PCM fetch/output/FIFO states,
and DAC captures after every edge. The retained `tests/audio/pipeline.csv`
is generated from that RTL, not from the C implementation. The source is the
same Frank van den Hoef MIT reference and revision above; its existing notices
remain applicable to this derived evidence. No simulator is bundled.

The stimulus changes volume from its reset value on the first measured edge,
so the RTL's combinational volume table settles before observation. The
uninitialized previous rate bit is normalized to zero only before its first
use; all observable samples and other recorded fields are fully defined.
The production model now matches all recorded fields and decoded signed output
at every one of these 4096 clocks. Ordinary CTest reads the retained trace and
does not require RTL, Icarus or network access.

## Clocked implementation acceptance, 2026-12-23

The C model matches all 36 recorded state/output columns after all 4096
reference clocks, including signed 24-to-16-bit conversion. PSG attributes and
FIFO writes/reset are consumed on the next 25 MHz edge; a write/read collision
uses the previous RAM value, and full/empty acceptance uses the pre-edge count.
The PCM byte fetch and volume stages run separately from the 16-channel PSG
fetch/calculation pipeline. DAC capture starts on edge 513 and repeats every
512 edges, retaining the previously completed mix. Electrical I2S edges and
analog output remain outside the host sample callback.

Each CPU also resumes 100 successive snapshots across active PSG/PCM pipeline
work and reproduces the complete continuation digest. Format 6 retains the
pipeline and pending writes; archived formats 1-5 are tested for migration and
resume. Missing old pipeline state is initialized deterministically, so old
waveform/replay output is not guaranteed to match a corrected implementation.
Native MSVC passes 21 CTests, Linux GCC/Clang 23. Both unchanged guests pass
VERA graphics/PSG/GAME acceptance with preserved base images. The optional
firmware backend and both-host startup snapshots still pass.
Evidence: `output/logs/emulator-finish/audio-pipeline-*`.
