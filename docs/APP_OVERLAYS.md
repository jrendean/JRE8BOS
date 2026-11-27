# App-local BASIC overlays

BASIC uses portable C on both 65C02 and Z80. A fixed frontend retains state
while code modules share one transient address range. This is an app-private
format; the resident OS ABI remains 0x002E. No interrupts are required or wired.

## Package and responsibilities

Deploy these **six matching files** under OS; normal make targets stage them
and regenerate the managed emulator sdcard.img. SAVE protects all six basenames,
case-insensitively, including paths with a directory prefix.

| File | Responsibility |
| --- | --- |
| BASIC.COM | Fixed console/input, context, storage-transfer bounce buffers, module dispatcher, deferred SAVE, cleanup |
| BASIC.OVL | Editing, RUN/control flow, numeric execution, LIST and source LOAD |
| BASICIO.OVL | FOR setup, INPUT editor, DATA/READ/RESTORE and LED |
| BASICSTR.OVL | String evaluation/functions/comparisons, PRINT, string target/RHS evaluation, numeric expression preparation |
| BASICMEM.OVL | DIM, numeric array writes, atomic string commits/MID$ patching and direct file-command parsing/protection |
| FWRITE.OVL | App-linked FAT file replacement, streaming source from a fixed callback |

## Memory and ownership

| Range | Use |
| --- | --- |
| $2D00-$3FFF | Fixed frontend and 682-byte fixed BSS (context, input, cache transfer buffer); all bank-transfer buffers are here |
| $4000-$41FF | Flat-only 512-byte scratch: LOAD sector workspace or string commit mailbox |
| $4200-$7CFF | Exactly one loaded code overlay, including its private BSS |
| $7D00-$7EFF | Required minimum 512-byte stack reserve, C stack top $7F00 |

The scratch mailbox contains a resolved selector/record address, RHS length,
MID$ start/count/mode and 256 RHS bytes. It holds no pointers into a discarded
module. It is smaller than 512 bytes on guest and native layouts. LOAD and a
pending string commit never own this scratch simultaneously. It remains flat
RAM across code loads. Resident bank services restore flat mapping before any
module accesses it; source/value bank transfers bounce through b->io in
fixed RAM. Never hand a pointer into $4000-$7FFF directly to bank services.

Source uses two 32 KiB bank objects (four physical banks, two catalog slots),
with at most 32,767 source bytes. Edits and LOAD build staging source and swap
handles only after success. SAVE streams active source without reconstructing
it in transient RAM. Numeric arrays reserve another 32 KiB object (two banks,
one slot) lazily. Strings reserve a 65,535-byte object (four banks, one slot)
on the first nonempty assignment or string DIM. With everything active BASIC
uses ten app banks and all four catalog slots. Allocation failures are reported;
no extra object is required per string array. RUN/NEW/successful LOAD/exit
release arrays and strings. Failed LOAD, edits, SAVE, END/STOP and errors retain
them. Numeric scalars retain their existing independent lifecycle.

## Yield, switch and resume

Engine API: init, submit, load, report, resume (five C pointers / 10 guest bytes).
I/O, string and memory APIs: execute(basic*) (one C pointer / two guest bytes),
with distinct checked module roles. Each module rebinds storage callbacks to its
own adapter code on entry; an address in the previous overlay is no longer valid.
Fixed console, input and deferred-SAVE callbacks remain callable throughout.
BASICIO binds its LED callback and initializes the shared LED driver from
current hardware state when handling LED.

1. Engine returns a request with logical row/column, execution text and stacks
   intact in fixed state. Eight FOR and eight GOSUB frames use logical offsets.
2. Frontend loads the requested module only after engine code has returned.
3. A module may return a further request: DIM goes from I/O to memory for the legacy private request; normal DIM and numeric array assignments now select BASICMEM directly. String
   assignment or accepted string INPUT stages the result and yields a commit.
   The frontend follows that request directly, without resuming the engine
   before the operation is complete.
4. On completion or error the frontend restores the engine (normally from its command-local RAM snapshot) and resumes exactly
   once. A module load failure also restores the engine before reporting error.
   LIST remains in the engine so source can be inspected after another module fails.
5. SAVE defers the writer switch until parsing has returned; the filename lives
   in the fixed input buffer and source reads use the fixed transfer callback.

Never switch overlays while their functions remain on the C stack. A failed
engine restoration is fatal to that session; fixed cleanup releases every
object directly through the OS rather than calling overwritten adapter code.

```mermaid
flowchart LR
    F[Fixed frontend] --> E[BASIC engine]
    E -->|returns request| F
    F --> I[BASICIO]
    F --> S[BASICSTR]
    I -->|DIM or accepted string input| F
    S -->|evaluated string commit or numeric array write| F
    F --> M[BASICMEM]
    M -->|completed operation| F
    F -->|deferred SAVE| W[FWRITE]
```

## Private module format, version 10

All words are explicit little-endian unsigned 16-bit values. Header is 20 bytes.

| Offset | Field |
| --- | --- |
| 0..3 | ASCII J8OV |
| 4 | Private version 10 |
| 5 | CPU 1=6502, 2=Z80 |
| 6 | Role 1=engine, 2=writer, 3=I/O, 4=string evaluator, 5=memory mutation |
| 7 | Reserved zero |
| 8 | Load base $4200 |
| 10 | Payload length |
| 12 | C API table address inside payload |
| 14 | BSS start, at or after payload end |
| 16 | BSS size |
| 18 | CRC16 over header bytes 0..17 then payload |

Loader checks magic/version/CPU/role/reserved byte, payload and BSS bounds,
API-table size/address, exact payload length and EOF, and CRC before publishing
the API pointer. BSS is zeroed after validation. The CRC uses the shared nibble
table. One bounded payload read avoids repeatedly traversing the FAT chain.
Build and validate_memory.ps1 enforce each region and the unchanged stack gate.
Version 9 added the memory role, request chaining and scratch mailbox. Version 10 moves LED callback ownership into BASICIO and binds the frontend to the engine layout used for its command-local snapshot; older
packages are rejected even where a particular module's C API is unchanged.

## Bounded string layout and atomic publication

Values are binary length-prefixed strings, never C strings. Maximum length is
255, including intermediate concatenations. CHR$(0) remains data. Scalar names
are separate from numeric and string array names. The bank object contains:

| Offset / size | Content |
| --- | --- |
| 0 / 26 bytes | Scalar selectors: 0=empty, 1/2=active record |
| 26 / 13,312 bytes | Two 256-byte records for each of 26 scalar names |
| 13,338 / 130 bytes | 26 string-array descriptors: valid byte, base LE word, upper bound LE word |
| 13,468 / remainder | Array allocations: N selectors followed by N pairs of 256-byte records |

A record contains one byte of length and up to 255 data bytes. Each array
reserves 513 bytes per element. The shared pool fits 101 elements total; the
largest sole array has inclusive upper bound 100. Reads resolve one index and
then its selector/record. DIM zeroes new selectors and writes descriptor metadata
before publishing its one-byte valid marker. Its allocation end is derived from
committed descriptors, so a failed DIM does not leak pool space. Existing valid
arrays are never overwritten by a new allocation. No garbage collector is needed.

Assignment evaluates a complete RHS in BASICSTR's 256-byte buffer, validates
the statement ending, copies it into flat scratch and returns. BASICMEM writes
the inactive record's bytes and length, then publishes one selector byte. A
failed transfer before publication preserves the old value. INPUT uses the
same staging/commit path after editing (79 characters numeric / 255 string).
MID$ assignment snapshots the RHS before loading the old target, patches only
the existing selected range, and uses the same atomic selector commit. It never
extends a value, and self-overlap is safe. Inactive failed writes may remain but
are unreachable and reused on the next assignment.

Substring evaluation validates full arguments then reparses selected byte
windows. Numeric conversion uses a small local window so nested calls cannot
clobber an outer concatenation. String comparison reparses two 32-byte windows,
compares unsigned bytes and then lengths. Shared four-level depth applies across
numeric/string grouping, constructors, substring arguments and array indexes.
The clipped-window helper deliberately compares byte operands after handling
wide skip/count arguments: this avoids a previously observed SDCC word-reload
miscompilation. Guest tests cover boundaries on both CPUs.

## Numeric preparation

LEN/ASC/VAL and string comparisons return integers in all expression contexts.
To keep the engine and I/O links bounded, BASICSTR prepares these read-only values
in the fixed current-statement copy. A four-byte private atom contains marker 1,
signed little-endian result and remaining-depth budget. Unused source-span bytes
become spaces, preserving logical columns. Stored source, LIST and SAVE contain
no private atoms. A one-shot READY flag resumes statements even when a coarse
engine detection found no numeric string operation to replace.

Preparation occurs only when a statement is reached, so preceding assignments
on a colon-separated line are visible. REM/DATA and zero-trip loop bodies are
not evaluated. PRINT and string assignments evaluate directly in BASICSTR.
Functions have no language-visible side effects. Error precedence in statements
with multiple independent faults is unspecified. Direct LOAD/SAVE filename
syntax is parsed in BASICMEM, with source LOAD then resumed in the engine.

## Build, checks and remaining work

Build using make app_6502_BASIC app_z80_BASIC or scripts/build_basic.ps1.
The build emits private maps and headers, trims Z80 zero BSS out of payloads,
and fails on a region overrun. Native MSVC tests and sim65 tests exercise shared
C; sim65 uses smaller source/string capacities and separate fixture drivers to
fit its 64 KiB address space. Native and real guest modules use full capacities.
Guest tests use native Windows unthrottled emulation at simulated 10 MHz, with
isolated SD images and IRQ disconnected. Missing, corrupt, truncated, wrong-CPU
and old-version modules must recover without calling overwritten code.

The 512-byte layout gate is enforced; measured worst-case stack high-water is
still open. Further SD code-load reductions remain tracked in BASIC_PLAN.md; the command-local engine snapshot below already reduces repeated engine loads;
request chaining is correctness machinery, not a claim that interactive speed
has been fixed. Wider strings, multidimensional arrays, string READ/DATA and
additional language/device bindings remain separate work.
Measured final image/BSS sizes (bytes), 2026-11-26:

| Region | 6502 image / BSS | Z80 image / BSS |
| --- | --- | --- |
| Fixed frontend | 4,108 / 682 | 2,904 / 682 |
| Engine | 15,097 / 0 | 13,840 / 2 |
| I/O | 11,985 / 464 | 10,414 / 466 |
| Strings | 14,562 / 256 | 12,816 / 258 |
| Memory | 11,626 / 256 | 9,435 / 258 |
| Writer | 13,839 / 559 | 12,242 / 563 |

Resident images are unchanged: 6502 31,681 bytes (319 bytes remain in its
reserved region), Z80 26,369 bytes. The guest format/role changes are app-local.
## Command-local engine snapshot (performance pass)

The fixed frontend snapshots the validated BASIC.OVL payload into the inactive
source object before the first code switch of a command. Restores use bounded
OS object reads and a dedicated 192-byte fixed transfer buffer, then clear
engine BSS. The software still switches only from fixed code after the previous
module returned. No bank-window pointer is passed to OS services. No extra
bank or catalog slot is reserved, and source/value capacities are unchanged.
The inactive source object is working space, not an undo/history copy.

The snapshot is invalidated before every submit (including edits, NEW and RUN),
and before resuming LOAD, which overwrites and may swap the staging object.
The snapshot is also discarded after a failed cache transfer; restoration then
uses the checked SD loader. Missing/corrupt module recovery still restores an
engine before reporting errors. Snapshot failure does not become a program error
when the validated SD fallback succeeds. Active source and values are never
used as cache space. SAVE reads active source only; all module names remain
protected from SAVE.

Build BASIC.OVL first, then compile the frontend with its payload/BSS bounds.
The SD loader verifies those engine bounds in addition to its normal header,
CRC, CPU, role and EOF checks. An engine restore never relies on source staging
contents after LOAD. Code and initialized runtime scratch (including cc65's
indirect-call jump vector) are snapshotted; engine BSS is reset as on disk loads.
The snapshot is limited to the current command and does not promise that SD
modules are cached across edits or later interactive commands.

Normal DIM and numeric array writes route straight to BASICMEM. Bare string
assignments and MID$ assignment skip the no-op numeric preparation request.
INPUT's literal prompt and destination name are excluded from the numeric
preparation scan; string-dependent expressions inside an index still prepare.
BASICIO owns LED driver workspace/callbacks, preserving MCR bits through the
same shared driver. This frees fixed space for the transfer buffer.

Current regions (code/payload + BSS, before the unchanged stack gate):

| Module | 6502 end | Z80 end |
| --- | --- | --- |
| Fixed frontend (682 BSS bytes) | $3FB6 | $3B02 |
| Engine | $7CF9 | $7812 |
| I/O | $72A1 | $6C80 |
| Strings | $7BE2 | $7512 |
| Memory mutation | $706A | $67DD |
| Writer | $7A3E | $7405 |

The 6502 engine has seven bytes before its code limit; future additions require
space recovery or a deliberate module redesign. The stack reserve is still
512 bytes; measured worst-case stack depth remains separate work. The resident
OS, public ABI 0x002E and disconnected IRQ configuration are unchanged.