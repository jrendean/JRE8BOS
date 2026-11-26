# App-local executable overlays

BASIC and the existing FAT writer do not fit together in the current transient
window. A fixed frontend retains program/variables while interpreter, I/O and writer
code take turns occupying the same RAM. Source now lives in two bank objects
using OS ABI `0x002E` bounded writes/reads; variables and transfer buffers stay
fixed. Applications never map banks directly. The reusable loader
is `src/apps/app_overlay.c`; entry tables are ordinary C interfaces.

## Package and layout

Deploy these matching CPU-specific artifacts together under `OS`:

| File | Contents |
| --- | --- |
| BASIC.COM | Fixed frontend, loader, streaming source callback, variables, input and transfer buffers |
| BASIC.OVL | Shared C interpreter, bank/file adapter and numeric runtime |
| BASICIO.OVL | DIM, PRINT, LED, INPUT editor, integer DATA scanner and RESTORE; own bounded storage adapters |
| FWRITE.OVL | Shared app-local FAT create/replace API, VERA SD transport and RTC timestamps |

Modules use absolute OS paths, independently of the current directory. Other
apps may use the same writer interface after reserving a compatible window.
These native-code modules are not portable `.BAS` source.

| Region, both current CPUs | Owner |
| --- | --- |
| `$2D00-$3FFF` | Fixed frontend code/data and persistent BSS, entirely outside the bank window |
| `$4000-$41FF` | 512-byte LOAD sector scratch, accessed only in flat mapping |
| `$4200-$7CFF` | One overlay, including its transient BSS |
| `$7D00-$7EFF` | Minimum 512-byte application stack reserve before `$7F00` |

The build rejects code/BSS crossing these boundaries. The reserve is a layout
gate, not measured worst-case stack usage. CPU/OS startup still owns the actual
stacks. Z80's private linker layout puts runtime `code_l` helpers before BSS
and removes zero BSS from the payload. 6502 images share the same cc65 zero-page
runtime layout. The loader zeros the declared BSS on each module load.

Current measurements (2026-11-25), excluding the 20-byte disk header:

| CPU | Fixed image / BSS | Engine payload / BSS | I/O payload / BSS | Writer payload / BSS | Highest overlay end, exclusive |
| --- | --- | --- | --- | --- | --- |
| 6502 | 4,236 / 494 bytes | 15,025 / 0 bytes | 11,174 / 200 bytes | 13,839 / 559 bytes | `$7CB1` |
| Z80 | 2,911 / 494 bytes | 13,758 / 2 bytes | 9,531 / 202 bytes | 12,242 / 563 bytes | `$77C0` |

Both pass the 512-byte gate. 6502 leaves 591 bytes before `$7F00`; Z80 leaves
1,856. Fixed frontend ends are `$3F7A` / `$3A4D`, below `$4000` on both CPUs.
The build and memory validator enforce this stricter buffer boundary. The
bank window overlaps engine/writer code and the 6502 C stack; only resident
bounded services may select a bank, restoring flat mapping before app execution.
The engine reads files one sector at a time into the reserved `$4000-$41FF` scratch,
avoiding repeated FAT traversal for each 64-byte bank transfer. The sector is
accessed only with flat mapping; copies into banks still bounce through fixed
RAM. Scratch contents are transient and never part of persistent context.

## Switching and failure recovery

DIM, PRINT, LED, INPUT, READ and RESTORE yield before any module switch. The
fixed frontend loads BASICIO, calls it, reloads the engine, then calls its
resume entry. Current statement text/cursor, logical PC, next-line offset,
loop/call stacks and DATA position stay in fixed context. BASICIO has its own
80-byte workspace and storage routines; it never calls an overwritten engine
callback. Console, key polling and cancellation callbacks stay fixed. This
also applies to file-mode execution. Every I/O statement currently reloads
the module/engine from SD; keep the matching files available during execution.
Each active module rebinds all four storage callbacks before use. Array metadata
stays fixed; DIM lazily allocates a third 32 KiB object (two banks, one catalog
slot), released on RUN, NEW, successful LOAD or exit. PRINT and LED also use
BASICIO to keep the 6502 engine inside its existing region.

The loader reads the complete bounded payload in one file request, avoiding
repeated FAT-chain traversal for each caller-sized chunk. It computes the same
CRC16 with a 32-byte nibble table. Exact length, EOF, header and CRC checks all
remain mandatory; no resident filesystem or emulator timing change is involved.

Missing/corrupt/wrong-version I/O reports File error after engine restoration,
retaining the program. A fatal engine restoration failure releases the bank
objects through fixed OS calls and exits without returning through invalid code.

No switch occurs while the interpreter is on the call stack. Its SAVE callback
validates the request and copies the filename into the fixed input buffer,
which is no longer needed after complete command parsing. After
`basic_submit()` returns to fixed code, the frontend loads FWRITE, calls its
replacement entry with a source callback/context/length, and reloads BASIC. A queued
write is skipped if parsing/callback validation already failed.

After an attempted writer load, including a corrupt or partly read one, fixed
code reloads BASIC before calling its API. Writer failure reports File error
while retaining source and variables. If BASIC cannot be loaded initially or
restored, fixed code prints `BASIC: cannot load OS\BASIC.OVL` and returns app
status 1 to the shell. It never returns through overwritten interpreter code.
Leaving the session loses unsaved in-memory source and releases all owned objects.
Fatal engine restoration also releases them using fixed OS calls, without
calling overwritten engine code.

BASIC.COM, BASIC.OVL, BASICIO.OVL and FWRITE.OVL basenames are protected from SAVE, regardless
of case/directory. Persistent state must stay outside the overlay. Program-mode
SAVE remains unsupported; a future implementation must use the yield boundary.

## Private module format, version 5

A 20-byte header precedes exactly the declared payload. Words are unsigned
16-bit little-endian fields, decoded explicitly:

| Offset | Field |
| --- | --- |
| 0..3 | ASCII `J8OV` |
| 4 | Format/C-interface version, 5 |
| 5 | CPU: 1 = current 65C02, 2 = current Z80 |
| 6 | Role: 1 = BASIC, 2 = replacement writer, 3 = BASIC I/O |
| 7 | Reserved, zero |
| 8..9 | Load address, currently `$4200` |
| 10..11 | Nonzero payload length |
| 12..13 | Absolute C API-table address within payload |
| 14..15 | BSS start, at or after payload end |
| 16..17 | BSS length, possibly zero |
| 18..19 | CRC16 of header bytes 0..17 followed by payload |

CRC: polynomial `$1021`, initial `$FFFF`, most-significant bit first, no
reflection/final XOR. This detects accidental corruption, not untrusted native
code. The loader checks magic, version, CPU, role, reserved byte, payload/API/BSS
bounds, exact read sizes, EOF and CRC before calling the API. C function pointers
are private to a matching compiler/CPU build, not a portable data-file ABI.
Bump the version for incompatible table/loader changes. Future profiles need
explicit memory layouts, CPU IDs and equivalent checks.
Version 2 introduced the banked host/context and streaming writer. Version 3
adds bounded loop/call stacks and logical statement positions to the context.
Version 4 adds the engine resume entry, key callback and persistent DATA/request
state. Version 5 adds persistent array metadata and further I/O requests.
Versions 1..4 are rejected; deploy all four matching files together.
There is no new resident ABI or resident size increase for these language features.

## Writer and validation

`FAT_MUTATION_ONLY` excludes unused read-file/listing entry points and iterator
state from the same shared FAT source. Its mount scratch aliases the work
sector: mounting has finished before source bytes are staged, and no read-file
state survives. The normal resident/COPY profile retains separate buffers.
`FAT_FILE_STREAM` adds a non-reentrant synchronous source callback with logical
offset, destination and exact byte count (at most 512). It must fill the entire
request or return an error, and must not call FAT itself. BASIC reads banks
through its fixed 64-byte bounce buffer, then copies into the writer sector
after flat mapping is restored. Callback failure frees the new chain before
directory commit, retaining the old file; legacy buffer-based calls remain
available and callback state clears after every attempt. APPEND
has a separate app adapter; ECHO still links both adapters, while replacement-
only users avoid APPEND. Empty files are supported. Cleanup preserves the
original data-write error, and the wrapper invalidates resident media caches
after an attempted mutation, including errors following a committed update.

The writer constructs a new chain, updates the directory entry, then releases
the prior chain. It is not a journal or power-fail-atomic transaction. Partial
sector/FAT-copy writes or uncertain commits may require filesystem recovery.

`scripts/build_basic.ps1` builds and bounds-checks each region; normal memory
validation checks packaged overlay headers/CRC too. `scripts/test_basic.ps1
-Guest -Full` exercises real ROM/OS/VERA-SD SAVE/LOAD, shorter/empty replacement,
failed paths, protected runtime files and source/variable preservation on both
10 MHz CPUs. `tests/basic/smoke.ps1 -Faults` also checks missing/corrupt/truncated
engines, missing/corrupt/wrong-CPU writers and version-4 module rejection.
Existing emulator models remain
unchanged; SD writes still use its volatile overlay.
Acceptance also covers source beyond 16 KiB, streamed SAVE/reload, transactional
edits and failed LOAD, repeated sessions and the public bank-write bounds.
`-IoOnly` covers INPUT retry/Ctrl-C, file-mode execution, cross-bank DATA and
RESTORE, plus I/O module absence/corruption/CPU/version/truncation recovery.
