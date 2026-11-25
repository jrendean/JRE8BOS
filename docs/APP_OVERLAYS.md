# App-local executable overlays

BASIC and the existing FAT writer do not fit together in the current transient
window. A fixed frontend retains program/variables while interpreter and writer
code take turns occupying the same RAM. This adds no resident vectors or raw
bank mapping and does not change SYSTEM.BIN or the OS ABI. The reusable loader
is `src/apps/app_overlay.c`; entry tables are ordinary C interfaces.

## Package and layout

Deploy these matching CPU-specific artifacts together under `OS`:

| File | Contents |
| --- | --- |
| BASIC.COM | Fixed frontend, loader, OS callbacks, source, variables, input and pending filename buffers |
| BASIC.OVL | Shared C interpreter and numeric runtime |
| FWRITE.OVL | Shared app-local FAT create/replace API, VERA SD transport and RTC timestamps |

Modules use absolute OS paths, independently of the current directory. Other
apps may use the same writer interface after reserving a compatible window.
These native-code modules are not portable `.BAS` source.

| Region, both current CPUs | Owner |
| --- | --- |
| `$2D00-$41FF` | Fixed frontend code/data and persistent BSS |
| `$4200-$7CFF` | One overlay, including its transient BSS |
| `$7D00-$7EFF` | Minimum 512-byte application stack reserve before `$7F00` |

The build rejects code/BSS crossing these boundaries. The reserve is a layout
gate, not measured worst-case stack usage. CPU/OS startup still owns the actual
stacks. Z80's private linker layout puts runtime `code_l` helpers before BSS
and removes zero BSS from the payload. 6502 images share the same cc65 zero-page
runtime layout. The loader zeros the declared BSS on each module load.

Current measurements (2026-11-25), excluding the 20-byte disk header:

| CPU | Fixed image / BSS | Engine payload / BSS | Writer payload / BSS | Highest overlay end, exclusive |
| --- | --- | --- | --- | --- |
| 6502 | 3,859 / 1,259 bytes | 10,215 / 0 bytes | 13,620 / 1,067 bytes | `$7B5F` |
| Z80 | 2,609 / 1,259 bytes | 7,608 / 2 bytes | 12,083 / 1,071 bytes | `$7562` |

Both pass the 512-byte gate. 6502 leaves 929 bytes before `$7F00`; Z80 leaves
2,462. The fixed frontend also stays below `$4200`. Future banked BASIC data
must still obey the OS buffer restrictions: the 6502 bank window overlaps part
of this address space, so do not map raw banks while executing these images or
assume every fixed-state buffer is outside that window.

## Switching and failure recovery

No switch occurs while the interpreter is on the call stack. Its SAVE callback
validates the request and copies the filename into fixed storage. After
`basic_submit()` returns to fixed code, the frontend loads FWRITE, calls its
replacement entry with the fixed source buffer, and reloads BASIC. A queued
write is skipped if parsing/callback validation already failed.

After an attempted writer load, including a corrupt or partly read one, fixed
code reloads BASIC before calling its API. Writer failure reports File error
while retaining source and variables. If BASIC cannot be loaded initially or
restored, fixed code prints `BASIC: cannot load OS\BASIC.OVL` and returns app
status 1 to the shell. It never returns through overwritten interpreter code.
Leaving the session loses unsaved in-memory source.

BASIC.COM, BASIC.OVL and FWRITE.OVL basenames are protected from SAVE, regardless
of case/directory. Persistent state must stay outside the overlay. Program-mode
SAVE would need a continuation design preserving this call-stack boundary.

## Private module format, version 1

A 20-byte header precedes exactly the declared payload. Words are unsigned
16-bit little-endian fields, decoded explicitly:

| Offset | Field |
| --- | --- |
| 0..3 | ASCII `J8OV` |
| 4 | Format/C-interface version, 1 |
| 5 | CPU: 1 = current 65C02, 2 = current Z80 |
| 6 | Role: 1 = BASIC, 2 = replacement writer |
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

## Writer and validation

`FAT_MUTATION_ONLY` excludes unused read-file/listing entry points and iterator
state from the same shared FAT source. The normal profile is unchanged. APPEND
has a separate app adapter; ECHO still links both adapters, while replacement-
only users avoid APPEND. Empty files are supported. Cleanup preserves the
original data-write error, and the wrapper invalidates resident media caches
after an attempted mutation, including errors following a committed update.

The writer constructs a new chain, updates the directory entry, then releases
the prior chain. It is not a journal or power-fail-atomic transaction. Partial
sector/FAT-copy writes or uncertain commits may require filesystem recovery.

`scripts/build_basic.ps1` builds and bounds-checks each region; normal memory
validation checks packaged overlay headers/CRC too. `scripts/test_basic.ps1
-Guest` exercises real ROM/OS/VERA-SD SAVE/LOAD, shorter/empty replacement,
failed paths, protected runtime files and source/variable preservation on both
10 MHz CPUs. `tests/basic/smoke.ps1 -Faults` also checks missing/corrupt/truncated
engines and missing/corrupt/wrong-CPU writers. Existing emulator models remain
unchanged; SD writes still use its volatile overlay.
