# Observed Z80 VERA FX reads

The installed Z80 board returns VERA register and DATA values, but DATA reads
do not advance either address port. All tested byte increments and directions
show this, in two matching VERACOMP observations. Its bank and address-high
observations match the 6502; 136 byte differences from the reference profile
are confined to increment results. The raw fixture is
`tests/vera/installed-z80-48.156.1.txt`, CRC32 `07F1A38E`, SHA-256
`E3BCF8604DE8C11D2DB2F7465C7F74F1E5A04AF5BA2A841F1D5EF26F11A67EBA`.

A follow-up C workload, uploaded into RAM through the existing CRC-verified
DEBUG loader, reads every scratch address explicitly. It confirms that cache
word writes, inverse nibble masks, transparent writes, half-byte writes and
signed multiply work. Read-triggered cache filling and accumulator commands
do not take effect. Both address-step observations are `00`; the same workload
in the reference R48 model gives `01`. Two matching runs verify restoration
of all 64 scratch bytes and complete DIR afterward.

The retained results are `tests/vera/installed-z80-fx.txt` and the accompanying
installed-module metadata. The 1812-byte RAM binary has SHA-256
`00041D4B22E5B83E4526F245F7A5409192F7310C458FE88BED5E703483D0F29E`;
it occupies `$6000..$6713`, with C entry `$6155`, outside the known DEBUG
loader. Intel HEX records carry checksums and the loader checks the total
byte count. No SD writes or new assembly are used.

`r48.156.1-z80` represents these observed FX read events. It keeps DATA/register
values and the clocked write, graphics and audio paths, but does not dispatch
FX events for reads. It is the default for new Z80 CLI/desktop sessions.
The 6502 defaults to `r48.156.1`. Select the independent reference on either
CPU with `--vera-profile r48.156.1`; rev4 remains available. Format-10 snapshots
retain the selected profile, including the Z80 mode.

This is a named host-cycle compatibility profile, not an inferred FPGA build
or an electrical diagnosis. The user-directed same-image assumption remains.
The cause could not be established from serial observations; it would require
checking the physical host read interface. SPI Auto-TX read-event behavior was
not measured by this workload and remains the reference behavior in the model.
The shipped SDK uses explicit SPI reads, whose physical file CRCs pass.

The original VERAFX1 scratch backup relied on DATA read increments, so its
Z80 restoration marker is not accepted as preservation evidence. VERAFX2 saves
and verifies every scratch address explicitly and reports read-step capability
separately. Its normal COMs and the PC capture are staged; the RAM loader
provides the follow-up without another card update:

```powershell
./scripts/utils/run_verafx_ram_z80.ps1 -Port COM4 -OutFile output/verafx-z80-ram.json
```

This requires the ordinary root shell, JP1 OPEN and the existing project Z80
toolchain. The loader verifies the installed DEBUG file by CRC32 before sending
any RAM records, and refuses an image outside the reviewed transient range.
