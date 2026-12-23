# Historical snapshot fixtures

These are project-generated snapshots from execution core revision `d686ca9`,
before the clocked audio pipeline. They contain synthetic ROM/flash programs,
zero RAM/card data and deterministic device state, not user software or files.
`test_cli.py` independently verifies their checksums, loads each version with
matching inputs, converts to format 6, and resumes the converted file.

Compile `generate.c` against that revision's headers and core library, not
current struct headers. Create `output/experiments/emulator-audio/legacy/` and
run from the repository root. Gzip each `vN.state` with mtime zero. The retained
compressed files are test data only; they are excluded from the runtime package.

All cases use a 4096-byte zero base card, 10 MHz and 1000 CPU cycles. ROMs are
32768 bytes of FF, with JMP $8000 (6502) or JP $0000 (Z80) in the first three
bytes; bytes 7FFC/7FFD are 00/80 for both. The AVR program is
`0C E0 07 BB 08 E0 08 BB FF CF` (set PB2/PB3 outputs, READY high, loop).

| Format | Host | Additional initial state |
| --- | --- | --- |
| 1 | 6502 | Default packet input |
| 2 | 6502 | One successful SD write in the statistics/count |
| 3 | Z80 | Flag-history extension, packet input |
| 4 | 6502 | Initialized card with pending erase range 1-2 |
| 5 | Z80 | The synthetic AVR firmware enabled at nominal 8 MHz |

Migrating older formats initializes the previously absent audio pipeline from
its saved sample-level state. Loading is supported; an old audio/replay trace
is not promised to reproduce a newer implementation's corrected waveform.
