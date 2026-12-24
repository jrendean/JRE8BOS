# R48 FX workload comparison

`VERAFX.COM` is a normal transient app for the existing 6502 and Z80 SDKs.
Run from the idle root shell with JP1 OPEN. It requires R48 and FX_CTRL zero;
otherwise it restores CTRL and exits without changing VRAM.

The workload saves/restores 64 scratch bytes at `$1F000`, both address ports
and CTRL. It checks a complete cache word, inverse nibble mask, transparent
cache bytes, half-byte address steps, signed multiply, accumulate/clear and
four-byte cache filling. It leaves FX control/math/cache disabled and clear.
Write-only FX cache/accumulator contents are not preserved; this is an idle
shell diagnostic, not an app to interrupt an active FX workload. No display,
SPI/flash, audio, IRQ or SD-write operation is issued during the workload.
Results are printed only after scratch restoration, using the ordinary console.

Both real CPU guests pass two cached launches, all 29 independently specified
result bytes, patterned scratch restoration and subsequent DIR. Base SD images
stay unchanged. Evidence: `output/tests/verafx/812761191bc1407584902d60f43d7fe4/`,
`output/logs/verafx-{build,guests,capture,staging}.log`. The actual PC capture
entry also passes with external serial I/O replaced by a fixture replaying
those guest reports, including CRC identity rejection and port cleanup.
This is emulator/host validation; physical results remain pending.

Build and stage:

```powershell
make app_6502_VERAFX app_z80_VERAFX
./scripts/stage_verafx.ps1
```

The updated files are actually present in the folders copied to the cards:

| CPU | Staged file | Bytes | CRC32 |
| --- | --- | ---: | --- |
| 6502 | `output/sd/6502/UTILS/VERAFX.COM` | 2144 | B8351A3D |
| Z80 | `output/sd/z80/UTILS/VERAFX.COM` | 1751 | C47A2848 |

Copy each CPU's staged SD folder to its card. This also carries the previously
staged slow/Auto-TX SPI-mask correction in STAGE0.BIN, SYSTEM.BIN and SD.COM.
Existing ROMs work with these updates; no ROM flashing or jumper operation is
needed. Restart and leave the boards at their root shell prompts.

The PC capture uses CRC32 to verify the on-card app before execution, runs
it twice and checks DIR. It retains raw serial and parsed observations even
when well-formed FX results differ from the candidate model:

```powershell
./scripts/capture_verafx.ps1 -Port COM3 -Machine 6502 -OutFile output/verafx-6502.json
./scripts/capture_verafx.ps1 -Port COM4 -Machine z80 -OutFile output/verafx-z80.json
```

Existing output files are refused. `scripts/test_verafx.ps1` exercises both
guest builds and the PC entry without boards. A successful physical comparison
would cover these bounded digital operations, not all FX modes, electrical
phase, analog audio or exact source-to-bitstream identity.
