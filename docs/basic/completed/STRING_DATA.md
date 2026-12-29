# String DATA/READ

Implemented and hardware-accepted on both 6502 and Z80 by user report (2026-12-02). This extends the existing
DATA scanner and string commit service, with no new overlay or OS ABI change.

```basic
10 READ A$,N,B$:PRINT A$;N;B$:END
20 DATA "score=",7," points"
```

Quoted strings, including empty strings, may be mixed with signed integer
literals. READ accepts mixed numeric/string scalars and existing one-dimensional
array elements. Types must match; there is no implicit conversion. Quotes have
no escape syntax. Commas, colons, spaces and THEN/ELSE inside quotes are literal
characters. Source lines still fit 79 characters and strings remain <=255 bytes.

The entire destination list is resolved before consumption or assignment.
`READ I,A$(I),B(I)` captures the entry value of I for both array destinations.
RESTORE and lifecycle/reset behavior are shared with numeric DATA.
Invalid literals and mismatched types leave the selected field unread. Earlier
successful assignments remain visible. Once a valid item is consumed, a failed
storage write does not rewind it; a failed string commit preserves its old value.

## Implementation and boundaries

Resolved targets and progress occupy 162 bytes at $4110, after the string
mailbox and before the overlay cache's reserved scratch. Compile-time checks
enforce both bounds. Numeric target descriptors reuse the string descriptor
shape with a disjoint tag range. This adds no fixed context, bank or catalog slot.

String reads stage one commit, unwind the I/O evaluator, use the existing
control-module assignment commit, then resume the saved target list. Numeric
reads stay in the I/O module. Shared INPUT/assignment storage and transactional
string records remain the single implementation. Unused string-record lookup
and VERA read helpers are omitted from the upload-only I/O build to make room.
Private package format remains 14; install the complete matching package.

6502 BASICIO now ends at $7CFC (four bytes below its code/BSS ceiling);
further language expansion needs another measured code-space recovery pass.
Stack reservations remain independent and unchanged. Package payload totals
grow by 228 bytes on 6502 and 309 on Z80. BASIC.COM, BASICCTL.OVL, BASICIO.OVL
and BASICSTR.OVL change; the other four package files are byte-identical.

## Automated evidence

Fourteen sim65 and fourteen native MSVC language fixtures pass, along with
both compilers' device and overlay-read fixtures. Sixteen focused candidate
guest cases pass (eight per CPU): string-data, io, string-input, conditionals,
flow, functions, extended-strings and stack-stress. Sampled minimum stack
margins are 129 bytes on 6502 and 64 on Z80, unchanged from preceding evidence;
these samples are not a worst-case proof. Both memory gates pass.

The paired numeric READ benchmark runs 20 iterations of RESTORE plus four
numeric destinations, after one warm-up RUN. It includes interpreter/overlay
overhead and performs zero warm SD reads:

| CPU | Baseline cycles | Candidate cycles | Change |
|---|---:|---:|---:|
| 6502 | 114,316,000 | 114,620,000 | +0.27% |
| Z80 | 100,504,000 | 100,745,000 | +0.24% |

Baseline is `0fb19fc`. These are emulator cycles, not physical timings.
See [measurements](STRING_DATA_PERFORMANCE.csv),
[guest results](STRING_DATA_RESULTS.csv) and
[matching package/script hashes](STRING_DATA_MANIFEST.csv). Both staged SD
folders and managed emulator images have been refreshed. The larger release
matrix gains string-data as a permanent case; that full matrix was not rerun
for this bounded feature.

## Accepted hardware check: one command on each CPU

Copy the matching `output/sd/<cpu>/OS` BASIC package and
`output/sd/<cpu>/BASIC/TESTS/STRDATA.BAS` to the SD card. Then run:

```text
BASIC BASIC/TESTS/STRDATA.BAS
```

Both systems passed this check by user report (2026-12-02). This procedure is
historical acceptance, not a recurring test request.

No interaction is needed. Expect four PASS lines (mixed scalars/arrays, RESTORE,
captured array index, expression index), then `STRING DATA CHECK COMPLETE` and
the shell prompt. Any FAIL or BASIC error is a failure. No earlier hardware
scenario needs repeating for this change.

Automated regression coverage includes mixed types, empty/punctuated strings,
repeated destinations, array-index capture, RESTORE, skipped DATA, exhausted and
malformed data, destination prevalidation, storage-failure preservation and
cancellation. The guest `string-data` case runs this same file plus direct-mode
recovery and a DATA scan beyond the first 16 KiB source bank.

Local build/test/profile evidence is under `output/string-data-*.log` and
`output/tests/basic/string-data/`.
