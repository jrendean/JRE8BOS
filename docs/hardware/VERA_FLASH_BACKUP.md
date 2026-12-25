# Read-only VERA flash backup

Current emulator direction: use the verified full 6502 image for both boards,
as explicitly directed by the user; the Z80 prefix matches. A full Z80 dump is
optional evidence, not a prerequisite. Speed work has ended. Next work uses
the [short installed-target compatibility observation](VERA_COMPATIBILITY.md),
with JP1 open throughout, rather than another flash transfer.

`VERADUMP.COM` is a normal resident transient app for either existing CPU.
`scripts/utils/vera_flash_backup.ps1` receives its binary output on a Windows PC.
It needs Windows PowerShell 5.1 or compatible Windows PowerShell with .NET
serial-port support; no Python or separate serial package is needed.
The C# transport and `raycast_serial.ps1` must remain alongside the receiver.

The app issues only JEDEC ID (`9F`) and ordinary Read Data (`03`) as flash
commands. It contains no write-enable, erase, program or reconfigure operation.
The SPI DATA register is written to clock read commands/dummy bytes; those
register writes do not program flash. The app retains the current UART baud
and uses raw bytes so newline, NUL, XON/XOFF and high-bit data survive unchanged.

## Build and install

From the repository root:

```powershell
make veradump
```

This builds both ordinary COM apps and stages them at:

* `output/sd/6502/DIAG/VERADUMP.COM`
* `output/sd/z80/DIAG/VERADUMP.COM`

The same target creates `output/tools/vera-flash-backup.zip` with both CPU
binaries, this guide and the three PC-side files. In that bundle, the app paths
are `6502/VERADUMP.COM` and `z80/VERADUMP.COM`; run the PC commands from the
unpacked root so `scripts/utils/vera_flash_backup.ps1` and its companions stay together.

Copy the correct CPU's file to `DIAG/VERADUMP.COM` on that board's card.
No ROM, STAGE0 or SYSTEM update is needed. Close JP1 only after the app has
loaded into RAM and the receiver explicitly asks. The SD card is unavailable
while JP1 selects flash. The staged CRC32/SHA-256 record is
`output/logs/veradump/staging.json`; the installed file can be checked with the
existing `CRC32 DIAG/VERADUMP.COM` command while JP1 is open.

`VERADUMP` can be launched as a normal shell command. The PC script normally
launches it itself, after opening the serial connection. Close PuTTY or other
terminal programs using that COM port first, and leave the board at a shell
prompt with JP1 open. `-AppCommand` can supply a path when needed.

## Capture over serial

For the current 6502 board on COM3:

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\utils\vera_flash_backup.ps1 -Port COM3 -OutFile .\output\vera-backups\6502-vera-1.bin
```

For the current Z80 board, use COM4 and a different output filename. Defaults
are 38400 baud, 8N1, no flow control, DTR/RTS enabled, matching the current
boards. `-Baud` changes only the PC connection; the app does not change the
board's configured UART speed.

### Optional faster transfer

The updated app and receiver support `-TransferBaud 57600` or
`-TransferBaud 115200`. Keep `-Baud 38400` for the current shell. For example,
after installing the updated Z80 `DIAG/VERADUMP.COM`:

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\utils\vera_flash_backup.ps1 -Port COM4 -OutFile .\output\vera-backups\z80-fast-test.bin -Length 4096 -TransferBaud 115200
```

The app loads at the console speed, acknowledges switching at that speed,
drains its transmitter, then changes the divisor. The PC changes speed and
probes the app before asking to close JP1. All flash traffic and the OPEN_JP1
handshake then use the transfer speed. After JP1 is restored, the app sends
DONE, drains the transmitter and restores the original divisor before exiting;
the receiver also returns to the console speed. The current boards use divisor
3 at 38400, 2 at 57600 and 1 at 115200. No ROM or SYSTEM update is needed.

The default does not negotiate a speed change and works with the original app.
Faster transfers require the updated app on the card; changing only `-Baud`
does not configure the board. If recovery is needed at the fast speed, use
`-Port COM4 -Baud 38400 -TransferBaud 115200 -Finish`. If switching was never
acknowledged, retry recovery without `-TransferBaud` at the console speed.

Start with a short capture and an independent matching repeat before a full
read. CRC checking and retries remain enabled at both faster rates. The raw
2 MiB wire-speed floor at 115200 is about three minutes; CPU work, SPI reads
and acknowledgements add overhead. Actual improvement needs a physical test.
New captures stop the `seconds` timer after the final data/footer acknowledgement,
before the jumper-restoration prompt, and print bytes per second. The JSON
`baud` is the transfer speed; `console_baud` records the original PC speed.
`timing_scope: transfer` distinguishes the new timing from older captures
whose `seconds` included the jumper-restoration wait.

The prompts enforce this order:

1. Leave JP1 **open** and confirm the board is at its shell prompt.
2. The script launches the app and waits for its READY marker.
3. Close JP1, then press Enter on the PC. The app reads JEDEC identification.
4. The PC receives the backup with progress, CRC checking and retransmission.
5. Open JP1 when prompted, then press Enter. Only this confirmation releases
   the app to invalidate the media cache and return to the shell.

With Winbond `EF 40 15`, the full capture is 2 MiB. The minimum raw transfer
time at 38400 baud is about nine minutes; CRC, acknowledgements and CPU work
add overhead. The first physical full capture's timer includes an unattended
wait for jumper restoration, as confirmed by the user, so it does not measure
transfer time or throughput. Nine minutes is only a wire-speed floor, not a
measured completion estimate. Unknown/absent chips are reported with their actual JEDEC bytes
and remain in the resident jumper-restoration state. Accepted IDs are Winbond
manufacturer EF, memory type 40/60, capacity exponent 14..18 hexadecimal
(1..16 MiB), using 24-bit addressing. Other flash families are not guessed.

For a quick first transport check, `-Length 4096` captures only the first 4 KiB.
`-Start` and `-Length` are byte counts; decimal or PowerShell hexadecimal values
are accepted. Length zero means all remaining flash. A partial-range capture
is not a complete firmware backup; its range is recorded in the JSON sidecar.

Run a second independent read into a new file and compare it with the first:

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\utils\vera_flash_backup.ps1 -Port COM3 -OutFile .\output\vera-backups\6502-vera-2.bin -CompareWith .\output\vera-backups\6502-vera-1.bin
```

Use the same range for both reads. Successful captures produce `.bin` and
`.bin.json` files containing JEDEC ID, range, byte count, CRC32, SHA-256 and
time/port details. Existing output, `.partial` or JSON files are never
overwritten. Data stays in `.partial` until the complete-image CRC and jumper
restoration handshake succeed; comparison failures also preserve that file.
Binary data is written to disk, not printed as a hexdump.
Port initialization happens before creating a partial file. If startup fails
before a flash request, the receiver removes only its own newly created empty
partial; pre-existing partial files and any requested capture remain protected.

## Cancellation and recovery

On an ordinary transfer failure the receiver sends ABORT and prompts to open
JP1. A disconnected or interrupted PC can leave the app waiting in RAM. It
does not automatically resume shell/SD activity on timeout or cancellation.
Reconnect with:

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\utils\vera_flash_backup.ps1 -Port COM3 -Finish
```

Open JP1 when prompted and confirm. Start a fresh capture into a new filename
after returning to the shell. `-Finish` is for a running VERADUMP app; it is
not a normal shell command or an automatic transfer-resume mechanism. Keep
JP1 open before any normal SD operation or restart.

## Wire contract

Each packet is `J8VF`, type (one byte), sequence (u32 LE), payload length
(u16 LE), payload and CRC32 (u32 LE). CRC32/ISO-HDLC covers all bytes preceding
the CRC, including magic/type/sequence/length. Maximum device payload is 260;
maximum host payload is 8. Invalid host CRCs/lengths are ignored and resynchronized.

| Type | Payload |
| --- | --- |
| 01 descriptor, sequence 0 | Protocol 01, three JEDEC bytes, capacity/start/count as u32 LE |
| 02 data, sequence 1 onward | Absolute flash address as u32 LE, then up to 256 bytes |
| 03 end | Total count and image CRC32 as u32 LE; next unique sequence |
| 04 error | ASCII error message |
| 10 begin, sequence 0 | Start and count as u32 LE; zero count selects the remainder |
| 11 ACK / 12 retry | Empty; sequence identifies the packet |
| 13 abort | Empty; stop transfer and remain resident |
| 14 JP1-open confirmation, sequence 0 | Empty; restore SD access and exit |
| 15 baud request, sequence 0, before BEGIN | One byte: UART divisor 1, 2 or 3; ASCII BAUD_SWITCH marker at old speed, then switch |
| 16 baud probe, sequence 0, before BEGIN | Empty; ASCII BAUD_READY marker at current speed; safe to repeat |

Device packet IDs are unique across descriptor/data/end. Retried packets reuse
their original IDs and cached bytes; retries never reread flash or update the
image CRC twice. The receiver validates address, length, sequence and final
count/CRC before publication. Duplicate packets are acknowledged without
appending data twice. Host control messages are paced in eight-byte chunks.
The app makes no filesystem call between READY and JP1-open confirmation.
Baud markers include a final LF; the receiver consumes it before switching.
The original divisor is restored only after the complete DONE marker is sent.

## Verification and provenance

Run `make test_veradump` or `./scripts/test/test_veradump.ps1`. The existing emulator
boots the real OS and each CPU's actual COM file; a test-only SPI endpoint
supplies known flash contents and asserts every opcode starts a read transaction.
Tests cover damaged BEGIN/ACK CRCs, repeated descriptors/data/end, stale ACK,
unaligned ranges and final partial blocks, transfers beyond 64 KiB/packet 255,
absent/unsupported flash, out-of-range requests,
abort before/during transfer, resident hold, SD restoration and a subsequent DIR.
Base SD images remain unchanged. The production C# receiver reads those raw
transcripts and checks exact binary bytes, CRC/sequence/range/footer failures
and preservation of existing output/partial/metadata files. This validates
software interoperability, not physical SPI timing or a board flash backup.

Software acceptance evidence: `output/logs/veradump-large-acceptance.log` and
`output/logs/veradump-receiver-final.log`, with transcripts under
`output/tests/veradump/56bd6d0f0ffa4e95a6d3c9220c1cb65f/`. Each CPU passed all
eight guest scenarios, including a 65,793-byte capture across address and
sequence carry boundaries. The PC receiver reconstructs both captures exactly.
The existing CRC32 COM files and SYSTEM images rebuild byte-identically.
The repeated short reads and successful full 6502 capture below establish
physical acceptance for that board. The subsequent short Z80 capture below
establishes physical transport acceptance at 115200, including the final
JP1-restoration/DONE handshake. The timed Z80 comparison and a second full
6502 capture at 115200 also passed, as recorded below. Full Z80 readback
remains a separate check.

Speed-switch software checks run thirteen scenarios per CPU: the original
eight, short reads at 57600/115200, cancellation before/during a fast read,
and a 65,793-byte fast read. They assert valid divisor changes, rejection of
damaged/invalid negotiation, repeatable probes, read-only flash access and
restored UART settings plus DIR. The guest host follows the production
eight-byte/5 ms control pacing. The production receiver verifies that fast
packet streams match its independently checked default-rate inputs. PC tests
also check switch-marker ordering, probe timeout/retry, DONE-marker ordering,
restoration and default/old-app behavior without opening physical ports.
Evidence: `output/logs/veradump-baud-acceptance.log` and
`output/logs/veradump-baud-host.log`.
All 26 guest scenarios and the PC checks passed, with transcripts under
`output/tests/veradump/9ec7edb0f59d4c6aa50066c1f2c1d675/`.

### First physical capture, 2026-12-23

The user completed the read and JP1-restoration handshake on the 6502 board
using COM3. `output/vera-backups/6502-test.bin` contains 4096 bytes starting at
address zero. The JSON sidecar records JEDEC `EF4015`, capacity 2,097,152 bytes,
CRC32 `247F03AC` and SHA-256
`667A0C857BECA8B3BB969BC3A8B8AD51CE2FE237BFE88D0554E5A7049BAB989B`;
the saved file's SHA-256 was independently checked on the PC.

The flash header contains `VERA R48.156.1`, `Lattice`, `DiamondNG`,
`Part: iCE40UP5K-SG48` and `Date: Jun 15 2025 14:07:`. This corroborates the
earlier version-register observation without identifying the source revision.
This is a successful physical transport check, not a full firmware backup.
A second independent COM3 read into `6502-test-2.bin` completed with
`-CompareWith` on the same day. Both saved 4096-byte files independently hash
to the SHA-256 above; both report CRC32 `247F03AC`. Short-read repeatability
and the host comparison path are physically verified.

The full COM3 capture `output/vera-backups/6502-vera-full.bin` subsequently
completed with 2,097,152 bytes, CRC32 `6788F51F` and SHA-256
`9AF2DFC437A68E3EFAA1DC71A1EAE8302D00401C353D8FAB2C9AE855E891275F`.
Both checksums were independently recomputed from the saved file, and its
first 4096 bytes match the short captures exactly. The sidecar records
4538.43 seconds including an unattended wait for jumper restoration; the user
confirmed walking away, so this is not a transfer-speed measurement.

The second complete COM3 capture, `output/vera-backups/6502-vera-fast.bin`,
completed at 115200 and passed `-CompareWith` against the original full read.
Both saved 2,097,152-byte files independently hash to the full-image SHA-256
above; both report CRC32 `6788F51F`. Transfer-only time was 1910.8757839
seconds (31 minutes 51 seconds, about 1097 bytes/second). This establishes
full-read repeatability across both rates on the 6502 board. The JSON UTC
completion is 2026-12-24T00:45:19.6959783Z (December 23 local time).

### Z80 faster-rate physical capture, 2026-12-23

`output/vera-backups/z80-fast-test.bin` completed on COM4 with 4096 bytes
starting at zero, transfer baud 115200 and console baud 38400. Its saved
CRC32 `247F03AC` and SHA-256
`667A0C857BECA8B3BB969BC3A8B8AD51CE2FE237BFE88D0554E5A7049BAB989B`
were independently recomputed and match both earlier 6502 short reads.
JEDEC is `EF4015`, capacity 2 MiB; the header also says `VERA R48.156.1`
with the same June 15, 2025 build date. Matching prefixes do not establish
that the complete flash contents of both boards are identical.

The new timer records 3.9742226 seconds (about 1031 bytes/second), excluding
the human jumper-restoration wait.

The subsequent `z80-38400-test.bin` read completed at 38400 in 4.0361283
seconds (about 1015 bytes/second), with `-CompareWith` against the fast read.
Both saved files independently hash to the SHA-256 above. This also verifies
that a normal-speed launch works after returning from a faster transfer.
The paired times differ by only about 1.5%; with one sample at each rate,
this does not establish a meaningful speed improvement. The UART baud rate
appears to be a small part of the current total cost; CPU/SPI/CRC/host overhead
would need profiling before choosing an optimization. Do not claim a threefold
speedup from the threefold baud increase. A linear estimate from the short
capture is about 34 minutes for 2 MiB, not a full-transfer measurement.

A full Z80 capture remains pending. The user reported a possible stop around
one-third to halfway through a Z80 run; no failed full-run file/log is present
in the backup directory to establish its cause. The successful full 6502
transfer does not by itself isolate a Z80 hardware, app or host issue.

PC startup regression checks additionally execute the real `-Port` binding and
failed-open path, then inject only an in-memory serial constructor to check
post-open cancellation, empty-file cleanup, port disposal and identical retries.
The port name is stored separately from the shared serial connection object,
avoiding PowerShell's case-insensitive `$Port`/`$script:port` name collision.
Evidence: `output/logs/veradump-startup-fix.log` and
`output/logs/veradump-receiver-fix.log`. Guest binaries are unchanged by this fix.

CRC32's four-byte nibble primitive is shared with the existing CRC32 utility
in `src/apps/common/app_crc32.h`; it is the existing independently generated ISO-HDLC
table, not an imported implementation. The PC uses an independent bytewise
polynomial implementation and the published `123456789` check value.

SPI behavior is an independent implementation based on Winbond's
[W25Q16JV datasheet, Revision G, March 22, 2018](https://www.mouser.com/datasheet/2/830/w25q16jv_spi_revg_03222018_plus-2487087.pdf),
standard SPI instruction table and JEDEC/Read Data sections. JP1 routing is
specified by Joe Burks/Frank van den Hoef's
[rev4 schematic at 9e05b13](https://github.com/jburks/vera-module/blob/9e05b13db19a6ffa143d12c4458c8ce7c531bfeb/pcb/rev4/vera-module-rev4.sch).
No vendor source, HDL, programmer implementation, firmware or datasheet text
is imported. The prior [identity investigation](VERA_SPI_REVIEW.md) records
the branch/version audit and why a backup is useful.
