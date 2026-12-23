# Pinned PCM RTL fixture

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
