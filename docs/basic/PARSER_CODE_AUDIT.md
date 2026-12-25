# BASIC parser and module-ownership audit

The subsequent [input audit](INPUT_CODE_AUDIT.md) supersedes the frontend hash
below; its manifest is current. The parser overlay measurements and evidence
remain unchanged. Both slices are committed in the 2026-12-05 VI/BASIC audit batch.

2026-12-05, baseline `69245d7`. This is a bounded continuation of the
[repository audit](../audit/CODE_AUDIT.md), not a completed review of every BASIC,
device, SDK or emulator implementation. Changes are committed alongside
the [VI audit slice](../completed/audit/VI_CODE_AUDIT.md).

## Reviewed paths and decisions

Reviewed engine edit/load/run/resume ownership in `basic.c`; expression and target
parsing in `basic_value.c`, `basic_line_number.c` and `basic_arguments.c`;
preparation and string evaluation in `basic_prepare.c` and `basic_string.c`;
branch/DIM/file-request handling in `basic_memory.c`; and the INPUT/DATA/READ,
RESTORE, FOR/NEXT and call paths in `basic_io.c`. Followed string target,
record/commit/mail handling in `basic_string_target.c`, `basic_string_store.c`,
`basic_string_commit.c`, `basic_string_mail.c` and `basic_string_execute.c`.
Checked their guest bindings in `basic_guest.c`, `basic_store.c`,
`basic_io_overlay.c`, `basic_overlay.c` and channel ownership in
`basic_channels.c`/`basic_file.c`. Frontend/control startup, callback rebinding
and cleanup were checked in `basic_app.c`/`basic_control.c`; this does not claim
a full review of their input transport, graphics, audio or assembly backends.

- **A19, redundant boundary wrappers:** `basic_io.c` and `basic_memory.c` each
  defined an `end` function that only called `basic_boundary`. Call the shared
  helper directly. The removed functions added no policy, state or validation.
  All existing whitespace/NUL/colon/ELSE decisions and cursor updates remain.
- **A20, deliberate parser separation:** trial reuse of `basic_line_number`
  for the local IF/ELSE destination scan grew BASICMEM by **157 bytes on 6502
  and 86 on Z80**, with unchanged BSS. Rejected and reverted. Each overlay
  must contain its executable dependencies; source sharing here does not imply
  that the already loaded engine parser is callable after a module switch.
  The local scan's positive literal/range contract is retained and commented.
- INPUT and DATA share their signed integer parser. VAL intentionally accepts
  numeric prefixes and no-digit strings, whereas INPUT/DATA require a digit
  and let their callers validate the tail and choose retry/Bad DATA. Line
  references reject signs and zero; expression literals also participate in
  unary evaluation/depth handling. These similar loops are not interchangeable.
- Engine source loading accepts a missing final newline and validates into
  the spare object before publication. The I/O record scanner consumes the
  resulting normalized records and reports Bad DATA on malformed records.
  Their buffer/error/active-versus-spare contracts differ; no forced merger.
- Storage callbacks are rebound whenever an overlay begins executing. Fixed
  frontend callbacks and context survive swaps; pointers to replaced overlay
  implementations cannot be reused. Bounce buffers stay in flat RAM during
  resident bank calls. These copies are required by the mapper contract.
- Numeric DIM publishes its descriptor only after initialization. Strings
  publish a double-record selector last; failed fresh allocations are released.
  LOAD preserves the old active source until validation succeeds. Retain these
  transaction boundaries rather than merging superficially similar cleanup.
- BASIC already resets owned object IDs and mutable service defaults on cached
  launch. No counterpart to VI's stale cache-ID fix is needed in this path.
  Read-channel cleanup remains shared between RUN/NEW/LOAD/error/termination.

No external code is introduced. Added comments explain the parsing contracts
and the measured reason for the retained local branch scanner.

## Fresh build measurements

Same installed compilers and production flags for baseline and candidate.
Payloads exclude the 20-byte overlay headers.

| CPU / overlay | Before | After | Saved | BSS before/after |
| --- | ---: | ---: | ---: | ---: |
| 6502 BASICIO | 13598 | 13586 | 12 | 8 |
| 6502 BASICMEM | 14689 | 14677 | 12 | 2 |
| Z80 BASICIO | 12330 | 12304 | 26 | 10 |
| Z80 BASICMEM | 12481 | 12466 | 15 | 4 |

Package payload savings are **24 bytes on 6502 and 41 bytes on Z80**. BSS,
fixed frontend length/end, bank reservations, scratch buffers and stack gates
are unchanged. Removing wrapper calls requires no new evaluator frames.
This is a measured code-space cleanup, not a claim of a large overall speedup.

The existing warm DATA/RESTORE workload at simulated 10 MHz remains free of
SD reads. 6502 cycles change from 108,767,000 to 108,776,000 (**+0.008%**);
Z80 cycles change from 88,356,000 to 88,268,000 (**-0.100%**). Reported cycle
counts include module transitions and use the harness's polling granularity;
these tiny whole-workload differences do not establish hardware latency gains.

BASIC.COM changes only its expected module tuples to match the new overlays;
its length remains 4723/4194 bytes (6502/Z80). BASIC.OVL, BASICCTL, BASICDEV,
BASICSTR, BASICFIL and FWRITE are byte-identical to the fresh baseline.
The [package manifest](PARSER_AUDIT_MANIFEST.csv) records all nine files per CPU.
ROM, SYSTEM, VI and ATtiny are unchanged by this BASIC slice.

## Validation and reproduction

The existing language suites cover literals/ranges, inline/nested branches,
loops/calls, INPUT/DATA/RESTORE, strings, arrays and failure preservation. No new
language feature or public/private ABI/layout change is introduced. The existing
both-compiler media, bitmap and overlay-read fixtures are retained.

```powershell
scripts/build/build_basic.ps1 -Machine 6502
scripts/build/build_basic.ps1 -Machine z80
scripts/test/test_basic.ps1
. scripts/common/toolchain.ps1
$null=Build-HostGuestHarness -Destination output/tests/basic/basic-guest.exe
tests/basic/smoke.ps1 -Case conditionals,flow,io,data-performance
```

Fresh build baselines, the rejected parser experiment and the retained candidate
live in `output/experiments/basic-audit/{before,shared-line,direct-boundary}`.
Logs are under `output/logs/basic-audit-*`; test disk images remain under
`output/tests/basic`. Keep reproduction fixtures independent of parser code.

No mandatory hardware repeat is planned for direct calls to the same shared C
helper. Do not repeat the old BASIC release checklist for this change. Final
guest/profile results are recorded in the audit ledger before staging acceptance.

Final result: all 14 simulator language suites, both-compiler media/bitmap/overlay
fixtures and shared FILES/random/text-reader fixtures pass. The existing emulator
passes conditionals, flow, I/O and warm DATA cases on both CPUs (eight guest
cases). No physical acceptance is claimed for this slice; no mandatory manual
repeat remains for these wrapper-only changes.
Matching nine-file packages are staged under `output/sd/<cpu>/OS`; managed
emulator images are refreshed. VI retains its separately tested audit changes.

## Remaining scope

Continue the fixed frontend input/event queue and device-state paths, sprite/
graphics/audio consumers, broader app/SDK ownership and the remaining emulator/
tooling/logic audit. The parser/storage review above does not establish worst-case
stack depth, full fuzzing coverage, exact hardware timing or all-source provenance.
