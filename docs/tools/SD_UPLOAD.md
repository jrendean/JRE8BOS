# PC-to-SD serial upload

`SDRECV.COM` is a normal utility for both CPUs, staged in `UTILS/`. It writes
binary files through the existing FAT16 services. The PC companion needs Windows
PowerShell/.NET and the same serial connection used by the shell. No JP1 change,
ROM monitor, bank reservation or resident API change is required.

The first version supports **0 through 65535 bytes per file**, existing parent
directories, the current drive and existing 8.3 filenames. The PC rejects larger
files, traversal, spaces/wildcards and unsupported drives before opening the port.
Paths are limited to 31 characters. It does not create directories, extract
archives, resume a transfer after restarting the app or upload larger media files.

## First installation and use

Copy each CPU's own `output/sd/<cpu>/UTILS/SDRECV.COM` to its SD card once.
Leave JP1 open, reboot normally and leave the board at its shell prompt. Close
other programs using its serial port. Normal verification also needs the CPU's
`UTILS/CRC32.COM`, included in the ordinary staged card folder. The complete staged card folders also
include the updated HELP and the preceding capacity changes.

From the repository root on the PC:

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\utils\sd_upload.ps1 -Port COM3 -InFile .\myfile.bin -Destination A:/MYFILE.BIN
powershell -ExecutionPolicy Bypass -File .\scripts\utils\sd_upload.ps1 -Port COM4 -InFile .\output\z80\HELP.COM -Destination A:/OS/HELP.COM -Replace
```

The script launches `SDRECV <path>` automatically. Existing files are refused
unless `-Replace` sends `/Y`. After CLOSE, the PC waits for the shell, invokes
CRC32.COM on the destination through the same connection, and compares the
stored-file checksum before reporting `Saved and verified`. Elapsed time includes
that readback. A mismatch, missing verifier or missing prompt reports failure
with an explicit already-committed outcome; do not blindly repeat `/Y`.
There is no need to hexdump files. Uploading an application never launches it.

To bootstrap or replace CRC32.COM itself, use `-NoReadback` and verify it
separately afterward. This prevents automatically executing the newly uploaded
verifier. That explicit option reports the transfer CRC and says stored readback
was skipped; it does not report verified storage. Other uploads use readback by default.
The receiver remains at the current console baud, **38400**, with small paced
writes and receiver-driven flow control. It restores the shell UART state.

Ctrl-C stops the PC operation; its cleanup attempts a framed cancellation.
If the PC was interrupted or disconnected and the receiver is still active,
reconnect with `-Port COM3 -Cancel` instead of the upload parameters. Use this
only while SDRECV is active. The board also has bounded CPU-dependent idle/frame
polling and eight failed-attempt limits, so host loss does not wait forever.
Cancellation after publication cannot undo the committed file. If the final
result was lost, check the destination CRC before retrying with `-Replace`.

## Integrity, publication and limits

The receiver requests at most 256 data bytes at a time; the sender does not
stream into the UART while FAT/SPI is writing sectors. Every frame has a CRC32
and an absolute file offset. A damaged, out-of-order or repeated data frame does
not advance the file twice. The final file CRC must match the START metadata,
and the host must send an explicit matching COMMIT before the final callback
returns to FAT publication. Empty files use the same confirmation gate.

New data uses a separate FAT chain. Before publication, cancellation/bad CRC or
other failure releases that chain and retains the original destination. New-only
uploads use the create-only writer and cannot silently replace a file. Read-only,
hidden/system and directory protections remain enforced by the FAT writer.
After publication, repeated COMMIT packets replay the result without rewriting.

FAT16 is not journaled. Power loss/torn metadata writes or cleanup I/O failures
can leave orphan clusters or ambiguous outcomes. A reported cleanup failure can
follow successful publication. CRC checks catch transfer damage; they provide no
authentication or protection against a malicious peer. Use a trusted local port.

## Wire contract

Uses the existing `J8VF` byte framing/CRC helper from VERADUMP, with distinct
message types and the startup marker `J8SD1 READY\n`. All multibyte values are
little-endian. Header: magic (4), type (1), offset (4), payload length (2), then
payload and CRC-32/ISO-HDLC (4) over header plus payload. Initial/final XOR is
`FFFFFFFF`, reflected polynomial `EDB88320`, check value `CBF43926` for 123456789.
Only the payload length/sequence appropriate to the current phase is accepted.

| Type | Direction | Offset and payload |
| --- | --- | --- |
| 48 START | PC to board | Offset 0; uint32 length (<=65535), uint32 whole-file CRC |
| 49 REQUEST | Board to PC | Next file offset; uint16 requested count, 1..256 |
| 50 DATA | PC to board | Requested offset and exact requested bytes |
| 51 VERIFY | Board to PC | Total length; uint32 verified whole-file CRC |
| 52 COMMIT | PC to board | Total length; same uint32 CRC |
| 53 DONE | Board to PC | Received count; FAT status byte plus uint32 received CRC |
| 54 START AGAIN | Board to PC | Offset 0, empty; repeat metadata after bad/lost START |
| 55 CLOSE | PC to board | Empty; acknowledge result and return to shell |
| 56 ABORT | PC to board | Empty; abort before publication, then receive DONE/CLOSE |

The PC replays its last frame on timeout/damaged responses within its retry
limit. Data duplicates elicit the current REQUEST; COMMIT duplicates elicit
DONE. ABORT during the result phase also replays DONE and waits for CLOSE; it
does not release binary control frames into the shell. The receiver holds the
result for CLOSE within bounded retries. A new
transfer starts a new app; no unverified partial file is published.

## Validation and physical handoff

`make test_sd_upload` builds and exercises both real COMs through the existing
emulator, UART, VERA SPI and disk-backed FAT. It covers byte/sector/max-size
boundaries, replacement refusal/protections, corrupted frames/metadata, wrong and
duplicate offsets, cancellation at data/commit, whole-file/commit CRC mismatch,
result replay, disconnect and disk failure. An independent host FAT reader checks
stored bytes, FAT mirror agreement and prepublication cleanup. The host-client
fixtures separately cover retries, malformed responses, size/path preflight and
uncertain completion. `-Case` selects one guest scenario while fixing a failure;
`-HostOnly` runs the PC tests without guest builds.

Guest images default to four sectors per cluster, matching the physical cards;
`-SectorsPerCluster 1` or `2` selects another supported fixture geometry.
The [physical follow-up](SD_UPLOAD_PHYSICAL_20261224.md) records current board
results and remaining failures separately from software acceptance.

To validate a new installation after copying the receiver, upload
a binary on each board, verify its CRC with CRC32.COM, verify default refusal and
explicit replacement, and cancel a transfer while preserving an existing file.
Both boards now have the [updated ROM font](../WORK_STATUS.md#physical-rom-and-basic-confirmation).
SD upload does not program CPU ROMs or VERA flash.

Both current boards pass the bounded physical upload and editor/shared-writer
handoff. The physical record retains an initial Z80 SD I/O error that did not
recur in three maximum-size retries, including the repeated cancellation sequence.
A later Z80 console stall during command entry keeps a stability investigation
open; see that record for the exact observation and retained scratch paths.

Current [software evidence and physical handoff](SD_UPLOAD_VALIDATION_20261224.md)
and [file CRC/size identities](SD_UPLOAD_FILES_20261224.csv) accompany this milestone.
