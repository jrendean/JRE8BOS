# Clocked VERA graphics reference

## R48 compatibility profile

`bash emulator/tests/graphics/run_r48.sh /path/to/fpga/source` repeats the
independent renderer fixture against candidate revision
`9e05b13db19a6ffa143d12c4458c8ce7c531bfeb`, with upstream hash checks.
The retained `r48-graphics.csv` and `r48-graphics.bin` check 12,800 clocks and
every line-buffer byte. The C adaptation includes the corrected eight-pixel
flipped 2bpp tile offset and attribute-mode palette bit. MSVC and GCC pass
`graphics_pipeline_r48`; the older profile continues to match its own trace.
Runtime R48 rendering uses separate palette and sprite attribute RAM views;
CPU DATA reads retain the unmasked main-RAM shadow, matching the RTL wiring.
Installed-module FX/rendering equivalence still requires workload comparisons.

The layer and sprite engines in `src/devices/graphics.c` implement the registered
25 MHz renderers and shared VRAM arbiter from Frank van den Hoef's MIT-licensed
[VERA rev4 RTL, revision 65bd5378df14f63354c74bbf189820299debd834](https://github.com/jburks/vera-module/tree/65bd5378df14f63354c74bbf189820299debd834).
The [reference notice and hashes](../third_party/vera-reference/README.md) apply.

`tests/graphics/test_graphics.v` drives the original renderers, arbiter and RAM.
Sixteen cases cover all layer bit depths, tiles and bitmaps, attribute modes,
scrolling, sprite sizes/flips/depths, clipping, collisions and competing CPU
reads. They include disabled layers, either layer alone and both enabled.
The retained `graphics.csv` records 12,800 clocks of inputs and internal state;
`graphics.bin` records the complete layer and sprite buffers after each case.
These expectations come from RTL execution, independently of the C model.
CTest checks every recorded clock and every retained buffer byte offline.

With Icarus Verilog installed, reproduce from the repository root:

```sh
bash emulator/tests/graphics/run.sh /path/to/vera/fpga/source
```

The runner checks all four upstream file hashes before compilation. Validation
used Icarus Verilog 12.0 (Ubuntu 12.0-2build2). No simulator or upstream RTL is
bundled. The fixture uses RAM reads for CPU contention; it does not exercise
the upstream simulation branch's RAM write behavior.

MSVC, GCC and Clang pass the complete engine comparison.

The runtime now clocks those engines with CPU-access contention, double line
buffers, registered composition/scaling/palette stages and sprite clearing.
Presentation reads the RGB12 samples already emitted by the running device;
it cannot change renderer state. Before the first device clock, the existing
functional inspector remains available for initialization/debug fixtures.
Format 7 preserves every pipeline register, buffer, pending access and emitted
pixel. Formats 1-6 migrate with empty historical video buffers.

`test_scanout.v` separately drives the original composer, physical line buffers
and VGA output. Its retained `scanout.csv` checks 9,600 clocks, including both
buffer banks, upper-RAM aliases, scaling, borders and sprite erasure. Reproduce
with `run_scanout.sh` using a flat directory containing the five hash-checked
reference files. The fixture seeds the VGA counters to the hardware reset
position (the upstream Icarus branch deliberately starts near field end), and
defines RAM/pipeline initialization explicitly. It checks generated digital
pixels, not analog/electrical timing or the installed bitstream identity.

CPU DATA reads use separate retained prefetch bytes. Relative to the API
transaction, the IB write runs on edge 2, prefetch read on edge 3 and cached
result latch on edge 4. Address writes and DATA reads also initiate prefetch.
A write through one port leaves the other port's cached byte unchanged.
The edge ordering follows the pinned `top.v` fetch/save registers; it is a
deterministic digital phase convention, not a measured board CDC phase.
Focused fixtures check the delayed write, latch and cross-port stale value.
Audio and graphics now advance in chronological FPGA-edge order, retaining
read-before-write for shared attributes. Format 8 adds pending IB addresses,
write data, delay and both cache bytes; formats 1-7 remain loadable.
