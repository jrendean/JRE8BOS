# R48 FX workload comparison

`VERAFX.COM` is a normal transient app for the existing 6502 and Z80 SDKs.
Run from the idle root shell with JP1 OPEN. It requires R48 and FX_CTRL zero;
otherwise it restores CTRL and exits without changing VRAM.

The version-2 workload explicitly addresses and saves/restores 64 scratch bytes
at `$1F000`, both address ports
and CTRL. It checks a complete cache word, inverse nibble mask, transparent
cache bytes, half-byte address steps, signed multiply, accumulate/clear and
four-byte cache filling. It leaves FX control/math/cache disabled and clear.
Write-only FX cache/accumulator contents are not preserved; this is an idle
shell diagnostic, not an app to interrupt an active FX workload. No display,
SPI/flash, audio, IRQ or SD-write operation is issued during the workload.
Results are printed only after scratch restoration, using the ordinary console.
The report also records the measured DATA0/DATA1 read increments. It does not
rely on those increments to preserve scratch memory.

Both real CPU guests pass two cached launches, all 29 result bytes and both
read-step observations for their installed-board profiles, patterned scratch
restoration and subsequent DIR. Base SD images stay unchanged. Evidence:
`output/tests/verafx/3d9b93885cc84ccc9ab19ec0d60f7b58/`,
`output/logs/verafx2-board-guests.log`. The actual PC capture
entry also passes with external serial I/O replaced by a fixture replaying
those guest reports, including CRC identity rejection and port cleanup.
The 6502 physical cache/nibble/transparency/MAC comparison passes twice.
The Z80 RAM follow-up confirms the same write paths, but read-triggered
increments, cache filling and accumulator commands are absent. Its separate
board profile reproduces those observations. [Exact evidence and limits](../../emulator/docs/Z80_VERA_READS.md).

Build and stage:

```powershell
make app_6502_VERAFX app_z80_VERAFX
./scripts/build/stage_verafx.ps1
```

The updated files are actually present in the folders copied to the cards:

| CPU | Staged file | Bytes | CRC32 |
| --- | --- | ---: | --- |
| 6502 | `output/sd/6502/DIAG/VERAFX.COM` | 2331 | A0D6C287 |
| Z80 | `output/sd/z80/DIAG/VERAFX.COM` | 1897 | 86EC0B41 |

The user has installed the staged SDK updates: STAGE0.BIN, SYSTEM.BIN and
SD.COM file identities now match by on-card CRC32 on both boards, with working
SD reads and the expected RTC presence. The table above is the newer, safer
VERAFX2 app; copy it on a future card update if desired. Existing ROMs work.
The serial RAM follow-up below avoids another card update for this diagnostic.

The PC capture uses CRC32 to verify the on-card app before execution, runs
it twice and checks DIR. It retains raw serial and parsed observations even
when well-formed FX results differ from the candidate model:

```powershell
./scripts/utils/capture_verafx.ps1 -Port COM3 -Machine 6502 -OutFile output/verafx-6502.json
./scripts/utils/capture_verafx.ps1 -Port COM4 -Machine z80 -OutFile output/verafx-z80.json
./scripts/utils/run_verafx_ram_z80.ps1 -Port COM4 -OutFile output/verafx-z80-ram.json
```

The capture selects the reference 6502 or measured Z80 board expectations
explicitly. Existing output files are refused. `scripts/test/test_verafx.ps1` exercises both
guest builds and the PC entry without boards. The physical comparisons
cover these bounded digital operations, not all FX modes, electrical
phase, analog audio or exact source-to-bitstream identity.

VERAFX1's Z80 restoration marker is not accepted as preservation evidence:
it relied on DATA read increments. Use VERAFX2 or the explicit-address RAM
follow-up, which verifies every scratch byte independently.
