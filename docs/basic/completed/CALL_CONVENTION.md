# BASIC parser calls and token matching

> Completed milestone archive. Measurements and deployment instructions describe
> the recorded candidate, not a request to install or retest an older package.
> Historical hardware checks are retained as evidence, not recurring gates.
> Current priorities are in [NEXT_WORK](../../NEXT_WORK.md); active release gates
> are in the [release checklist](BASIC_RELEASE_CHECKLIST.md).

Measured 2026-12-01 against hardware-accepted commit `9e5d2f9`. This package
combines a shared C token-matching optimization with compiler register-argument
annotations for four internal helpers. Both CPUs get a measurable improvement.

## Final implementation

Token matching evaluates the existing ASCII conversion inline and returns on
the first mismatch, avoiding a helper call for each compared character. The
callable uppercase helper remains for target names and filenames. Both forms
share one conversion expression. The macro is used only with stable byte
expressions; incrementing arguments still go through the ordinary function.
The end-of-token checks retain the same letter/digit/dollar boundaries.

`basic_spaces`, `basic_upper`, `basic_letter` and `basic_boundary` have matching
register-call declarations and definitions. The installed z88dk `+z80` profile
selects SDCC with `sdcc_iy`; preprocessor and generated-call probes confirm the
backend and register passing. cc65 already uses its fast convention, so its
annotations alone produce identical binaries. Its gain comes from shared C
inlining, not a new convention.

Every direct caller includes the common header. Overlay entry tables and
storage/input callbacks keep their calling conventions, public OS ABI and data
layout. No helper pointer crosses an overlay boundary. Native/other compiler
builds retain the standard C fallback. No assembly implementation is added.

## Code and memory cost

| Overlay | 6502 payload before → after | Z80 payload before → after |
|---|---:|---:|
| BASIC | 14966 → 14984 | 13108 → 13037 |
| BASICDEV | 14440 → 14458 | 12662 → 12595 |
| BASICIO | 15071 → 15089 | 13735 → 13634 |
| BASICSTR | 15084 → 15102 | 13285 → 13167 |
| BASICMEM | 14721 → 14739 | 12254 → 12147 |

6502 trades 18 bytes per affected overlay (90 stored payload bytes total) for
faster matching. Z80 recovers 464 stored payload bytes overall. The 6502 engine
has 120 bytes free and BASICSTR has two; further growth requires recovery first.
Z80 engine/string reserves become 2065/1935 bytes. All regions fit their existing
limits. BSS, frontend sizes/reserves, source/string capacities, banks, writer
workspace and stack reservations are unchanged. Kernels, BASICCTL and FWRITE
are byte-identical to the baseline. Private format 14 is unchanged.

## Runtime measurements

Existing emulator, 10 MHz, IRQ disconnected. Warm RUNs repeat without edits;
all warm cases retain zero SD reads. The [candidate CSV](CALL_CONVENTION_PROFILE.csv)
compares with [CODE_SPACE_PROFILE.csv](CODE_SPACE_PROFILE.csv).

| Warm workload | 6502 before → after, million cycles | Z80 before → after, million cycles | Reduction, 6502 / Z80 |
|---|---:|---:|---:|
| Scalar loop | 9.166 → 8.966 | 8.945 → 8.298 | 2.2% / 7.2% |
| Numeric array | 10.080 → 10.017 | 8.944 → 8.750 | 0.6% / 2.2% |
| String mutation | 23.035 → 23.022 | 20.101 → 19.867 | 0.1% / 1.2% |
| LEN preparation | 15.221 → 15.153 | 13.504 → 13.254 | 0.4% / 1.9% |
| Three PRINTs | 5.279 → 5.279 | 5.156 → 5.089 | 0% / 1.3% |
| Graphics loop | 35.767 → 35.716 | 53.893 → 53.647 | 0.1% / 0.5% |

6502 cold string/LEN cases regress about 0.03%; other measured cases are
essentially neutral or improve. Z80 cold cases improve 0.5–2.1%. These are
sample workloads and emulator cycles, not new hardware timing evidence.

```powershell
.\scripts\performance\profile_basic.ps1 -Warm -IncludeDevice -Label call-convention-both
```

Local logs use `call-convention-both` under `output/tests/basic/performance`.

## Validation

The production-compiler fixture exercises all 256 byte values for uppercasing,
letter classification, token suffix boundaries and whitespace cursor position.
It additionally checks mixed-case ELSE boundaries, whitespace-prefixed bytes,
all first-byte values in keyword matching, and rejection of lowercase keyword
patterns, preserving the previous internal helper contract. Both compilers pass.

All 128 frozen release guests pass (64 per CPU), including sustained input,
Ctrl-C/recovery, storage, graphics, stack stress and all 70 module-failure
cases. All 13 simulator and 13 native language suites, both production-compiler
media/overlay fixtures, both memory gates and all 22 profile checks pass.
Sampled minimum stack margins remain 145 bytes on 6502 and 66 on Z80; sampling
does not prove the maximum possible depth.

The [manifest](CALL_CONVENTION_MANIFEST.csv) and
[per-case results](CALL_CONVENTION_RESULTS.csv) identify the final combined
candidate. Frozen evidence is under `output/tests/basic/release`:

- 6502: `e7b04eaf5b8d45129924d5fd30621dc7`.
- Z80: `612b8ff1d204451191ddc593fd7de2e1`.

Both SD folders and managed emulator images are refreshed. All 18 staged
package hashes match the frozen candidates. BASIC.COM and five overlays change
per CPU; keep all eight BASIC files together. Kernels and firmware are unchanged.

## Hardware checks

Passed on both 6502 and Z80 by user report (2026-12-01). This completes
hardware acceptance of this parser optimization. The minimum checks below
replace the broader regression checklist previously proposed for this patch.

Use the eight matching BASIC files in `OS`: BASIC.COM, BASIC.OVL, BASICCTL.OVL,
BASICDEV.OVL, BASICIO.OVL, BASICSTR.OVL, BASICMEM.OVL and FWRITE.OVL.
No kernel or firmware update is needed.

In interactive BASIC on each CPU, enter these three lines, preserving the
leading spaces on the first:

```basic
   a=7:pRiNt (a+3)*2
iF 0 tHeN pRiNt "BAD" eLsE pRiNt "OK"
a$="aZ":pRiNt a$
```

Expect 20, OK and aZ. These cover changed whitespace, case conversion, token
matching and internal helper calls. Controls, SAVE/LOAD, graphics, audio and
Ctrl-C do not require another manual pass for this patch; automated regression
checks cover them. Audio/PSG work remains paused.
