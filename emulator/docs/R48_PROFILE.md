# Installed-module compatibility profile

The `EMU_VERA_R48` profile combines the clocked address/FX engine, R48 audio
and layer changes with the existing VGA composer and sprite pipeline. The
candidate HDL pin is `9e05b13db19a6ffa143d12c4458c8ce7c531bfeb`;
[FX](FX_RTL.md), [audio](AUDIO_RTL.md) and [graphics](GRAPHICS_RTL.md)
document independent oracles and source attribution.

All 154 controlled BANK/HIGH/INC/SPI observations in the retained installed
48.156.1 report match this running profile. Original address context is not
treated as a controlled value. This establishes the observed register map;
it does not identify the exact source of the captured bitstream.

The separate `r48.156.1-z80` profile additionally reproduces the installed Z80
board's observed lack of FX read events. It matches that board's independent
154-row observation and explicit-address RAM workload. It is the Z80 frontend
default; the 6502 uses the reference R48 profile. [Measurements and exact scope](Z80_VERA_READS.md).

Runtime checks exercise registered writes and prefetch, independent port
caches, byte/nibble increments, cache write masks/transparency, dedicated
palette/sprite views and MAC peek versus access side effects. CPU DATA reads
always see main SPRAM, including raw high palette bytes; the display's separate
palette view masks those bytes to four bits. This also corrects the older
profile's mistaken masking of its CPU-visible palette shadow.

Snapshot format 10 includes the selected profile, FX pipeline and pending CPU
event, read latch and dedicated display memories. Each CPU passes 64 complete
machine continuations with active FX, graphics and audio. Formats 1 through 9
restore the older rev4 profile automatically. The frontend must select the
profile before boot; changing it resets the VERA device.

VGA output is covered. Composite/RGB15k output and interlace presentation,
additional physical FX modes, CDC/electrical timing and analog output remain outside
the evidence above. The 6502 has no audio amplifier. No new flash dump or
timing instrument is required to continue software integration.

The normal [VERAFX app and PC capture](../../docs/hardware/VERA_FX_COMPATIBILITY.md)
are built, staged and validated with both actual guests. Physical cache,
transparency, nibble and signed multiply observations now pass; the captured
Z80 read-event limitations are retained explicitly rather than treated as
reference-module parity. Both updated SDK/card file identities pass CRC32.
