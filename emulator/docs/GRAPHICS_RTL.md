# Clocked VERA graphics reference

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

MSVC, GCC and Clang pass the complete comparison. This acceptance covers the
engine and its supplied buffers. Connecting its clock, double buffers and
composition pipeline to the running VERA device remains a separate integration
step. It does not establish the installed board's bitstream identity or physical
LCD, bus, analog or electrical timing.
