# FILES and shared parser/code-space recovery

Implemented and hardware-accepted on both systems by user report (2026-12-02). Baseline: `45affa0`,
the accepted string DATA/READ commit. This is the first directory/file API slice;
OPEN, sequential file channels, EOF and channel writes are not implemented.

## FILES contract

`FILES ["directory"]` works directly and in numbered programs, including colon
continuation and IF arms. Without a path it lists the current directory.
Explicit paths are nonempty quoted literals, resolved by the existing OS path
service. String expressions, wildcards and file-name patterns are not supported.

It prints one OS directory entry per line, appending `/` to directories, in
directory order. An empty directory prints no entries. It uses the text console;
calling it during a BASIC graphics session reports Unsupported and normal
error cleanup restores text mode. Syntax is checked before directory access.
Missing/unreadable paths and directory-read failures report File error.
Ctrl-C reports Break. Every successful open is closed on success, read error
or cancellation; failed opens do not leave a directory cursor owned by BASIC.
No file contents are changed.

## Shared code and memory

- GOTO, GOSUB, RESTORE and source-record validation share one literal line-number
  parser. It retains decimal 1..32767, range errors and rejection of signed or
  expression line references. GOSUB no longer parses through a separate long
  integer loop, and RESTORE's duplicate parser is removed.
- Numeric digit temporaries use their actual byte range. Existing checked
  arithmetic, signed limits, evaluation depth and error behavior are retained.
- SAVE checks its protected basenames using the shared case-insensitive token
  matcher and a name table, removing an 80-byte temporary buffer and repeated
  comparisons. Protection remains exact and case-insensitive for every existing
  BASIC/FWRITE filename, including names following a slash, backslash or drive.
- TEXT uses one unsigned range check per coordinate/color; negative values and
  upper bounds still fail. FILES uses the shared LOAD/SAVE literal-path parser
  and OS directory ABI; no BASIC FAT implementation or new assembly is added.

Total package payload is 99,854 -> 99,859 bytes on 6502 and 85,957 -> 85,751
on Z80. The new feature therefore adds five bytes overall on 6502 and saves
206 on Z80. 6502 BASICIO's remaining code/BSS space rises from four to 127
bytes; BASICMEM has 231 bytes remaining. The engine has 11 bytes and the fixed
frontend nine bytes remaining, so more file-language features require further
code-space work. No source/string capacity, bank allocation, catalog slot,
fixed context, OS ABI or stack reservation changes. Package format remains 14.

## Validation and measurements

Fourteen language fixtures plus the new FILES fixture pass with sim65 and native
MSVC. Both production compilers' device and overlay-read fixtures pass. The FILES
fixture exercises the production body with a mock OS vector table, including
empty directories, open/read errors, cancellation, graphics rejection and cursor
cleanup. SAVE tests assert that every protected basename is rejected before
the storage callback, while an ordinary filename reaches that callback.

Focused guest checks cover FILES, flow, string-data, numeric I/O, functions,
graphical TEXT/PRINT and stack stress on each CPU. FILES includes direct/stored
use, empty directories, default/explicit paths, continuation, syntax/path errors,
IF arms, graphics rejection, Ctrl-C and recovery. All 16 focused guest cases
pass. Sampled minimum stack margins are 130 bytes on 6502 and 62 on Z80;
the preceding samples were 129/64. FILES itself samples 195/298 bytes free.
These are sampled paths, not a worst-case proof. Both memory gates pass.
The larger release matrix gains FILES as a permanent case; it is not a request
to repeat that entire matrix or earlier hardware scenarios for this change.

Paired warm/cold emulator profiles cover scalar, array, string, numeric-function
and PRINT workloads, with per-module/copy attribution and zero warm SD reads.
Across the four warm RUN workloads, changes range from -0.12% to +0.54% on
6502 and +0.03% to +0.67% on Z80. This is a code/stack recovery and feature
addition, with a small measured runtime tradeoff rather than a broad speedup.
These are emulator cycles, not physical timing. Evidence is retained beside
this report: [baseline profile](FILE_SERVICES_files-before.csv),
[candidate profile](FILE_SERVICES_files-after.csv),
[guest results](FILE_SERVICES_RESULTS.csv) and
[package hashes](FILE_SERVICES_MANIFEST.csv). Matching transition/entry CSVs
retain the profile's detailed attribution. Local logs are `output/file-services-*.log`.

## Accepted hardware scenario per CPU

Both physical systems passed FILECHK.BAS by user report (2026-12-02).
The procedure below records that acceptance; it is not a recurring test request.

Install the matching `output/sd/<cpu>/OS` BASIC package and
`output/sd/<cpu>/BASIC/TESTS/FILECHK.BAS`. Keep the normal GAMES directory from staging.
Run:

```text
BASIC BASIC/TESTS/FILECHK.BAS
```

No interaction is needed. The short GAMES listing should include GAME.COM and
TEXTDEMO.COM. Expect `PASS: FILES RETURNED`,
`PASS: GOSUB/RESTORE LINE REFERENCES`, then `FILE CHECK COMPLETE` and the shell
prompt, with no FAIL or BASIC error. This also exercises signed integer limits,
line 32767, subroutine returns and numeric/string RESTORE. No other hardware
scenario is requested for this candidate.

## Next file API boundary

Sequential read channels should be the next bounded feature after recovering
enough engine/overlay space. Define OPEN/CLOSE, line input and EOF together,
including handle limits, CR/LF handling, final unterminated records, overlong
records, errors, cancellation and cleanup on RUN/NEW/exit. Build on existing
OS read handles. Writes need a separate lifetime/failed-write contract using
the existing shared writer services; random records and append remain later.
