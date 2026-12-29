# BASIC sequential read channels

Implemented against `a255509`; hardware-accepted on both systems by user report (2026-12-02).
The preceding command-dispatch work is committed as `a255509`.

OPEN "literal/path" FOR INPUT AS #1/#2, CLOSE [#n], LINE INPUT #n,A$ and
EOF(n) work in direct/stored code. String-array targets are supported. The
[reference](../BASIC_REFERENCE.md#sequential-read-channels) defines EOF, errors,
record limits and handle lifetime. Write/append/random channels remain future work.

The reader is shared app-linked C (`app_text_read.c`), usable directly by native
COM apps through the existing file ABI. It handles CR/LF/CRLF, blank records,
unterminated final records and binary bytes. BASIC commits strings through its
existing target/mailbox services. Failed reads preserve the prior destination;
errors and termination close owned handles.

## Memory and performance

- A new BASICFIL overlay owns file parsing; BASICMEM and BASICFIL share the
  existing $C000 cache slot with paired invalidation. No additional app banks
  or catalog slots are allocated; peak remains 14 banks/four slots.
- Two 67-byte reader states fit after device state within BASIC-A's existing
  1 KiB state area. The fixed context grows by six bytes.
- Removing BASICMEM's unused string buffer recovers 256 BSS bytes on each CPU.
  The frontend shares service-pointer locals and initializes its live callback
  context directly. Explicit launch resets cover the shell's cached COM path;
  stale store IDs are invalidated before the initial module load.
- The 6502 fixed frontend has two bytes free, engine one, and string module six.
  Z80 has 246 fixed frontend bytes free. Further features need measured recovery;
  source/string capacities and the 512-byte 6502 software stack remain intact.
- BASIC uses private format 15; shared FWRITE/VI stay at 12, OS ABI stays 002E.
  Deploy all nine package files together. Error exits are nonzero; callers must
  not depend on one particular nonzero status.

Paired emulator profiles at simulated 10 MHz cover existing workloads, including
interpreter/module-copy costs. Warm scalar/array/string/function runs increase
by 1.4–1.9%, with zero SD reads throughout. These are bounded measurements, not
physical timings. See [before](READ_CHANNELS_BEFORE.csv) and
[after](READ_CHANNELS_AFTER.csv). Source snapshots/logs are retained under
`output/tests/basic/channels` and `output/channels-*.log`.

## Automated validation

The sim65 language suite and both-compiler media/overlay-read fixtures pass.
The shared reader fixture passes with sim65 and native MSVC: chunk boundaries,
CRLF splits, lengths 255/256, empty/binary records, I/O faults, cancellation,
corrupt state and idempotent channel cleanup.

All 58 focused guest cases pass (29 per CPU). Guest checks cover repeated cached launches, two interleaved channels,
MEM/FILE cache alternation, EOF lookahead without SD reads, arrays, retained
values on errors, invalid channel/syntax, protected package names, RUN/NEW,
failed LOAD, BYE, Ctrl-C and reopen. Five loader faults cover missing, corrupt,
wrong-CPU, truncated and CRC-valid previous-version BASICFIL modules.
The focused regression sweep covers dispatch, language/load/save, flow, I/O,
FILES/DATA, arrays/strings/functions, services, graphics/sprites and memory/stack.
Sampled software/reserved stack margins remain at least 130 bytes on 6502 and
60 on Z80; this is not a worst-case depth proof.

[Results](READ_CHANNELS_RESULTS.csv) and [package hashes](READ_CHANNELS_MANIFEST.csv)
record the tested artifacts. Both managed SD trees/images contain the candidate.

## Accepted hardware scenario per CPU

Both physical systems passed READCHK.BAS by user report (2026-12-02). The following procedure records that acceptance; it is not a recurring test request.

From `output/sd/<cpu>`, copy all nine matching BASIC package files in OS:
BASIC.COM, BASIC.OVL, BASICCTL.OVL, BASICDEV.OVL, BASICIO.OVL, BASICSTR.OVL,
BASICMEM.OVL, BASICFIL.OVL and FWRITE.OVL. Also copy BASIC/TESTS/READCHK.BAS,
BASIC/TESTS/READONE.TXT and BASIC/TESTS/READTWO.TXT. No ROM, OS or ATtiny update is needed.

Run this twice on each system, returning to the shell between runs:

```text
BASIC BASIC/TESTS/READCHK.BAS
```

No interaction is needed. Each run must print:

```text
PASS: TWO CHANNELS, BLANK LINES, ARRAYS AND EOF
PASS: CLOSE AND REOPEN
FILE READ CHECK COMPLETE
```

Expect the shell prompt with no FAIL or BASIC error. The repeated run covers
cached startup; the script covers both channels, blank records, array targets,
EOF and close/reopen. Previous hardware scripts do not need repeating.
