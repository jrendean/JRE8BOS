# Attribution/reuse audit: hardware check

Scope: the audit batch based on `a0dcf23`, 2026-12-04. Three checks per board;
earlier BASIC, game, input and audio test batteries are not reopened. Software
validation and remaining audit scope are in [the findings ledger](../../audit/CODE_AUDIT_FINDINGS.md).
All three scoped checks passed on both physical CPUs (6502 and Z80), by user report on 2026-12-05. This closes hardware acceptance for commit `e8cfdf1`; the broader repository audit remains open.

The final ROMs also remove a duplicate tokenizer and unused counter: 210/164
bytes of code recovered on 6502/Z80 and 2 bytes of RAM each. Recovery-monitor
commands and normal boot pass in both emulators. The three hardware checks
below are unchanged; use the latest ROMs and manifest from this batch.

## Install

Use the matching CPU's `output/rom/<cpu>/rom_burn.bin` and copy the matching
`output/sd/<cpu>` contents onto its SD card. Keep existing game configuration
and user files. This batch updates ROM, SYSTEM and OS utilities/shared FWRITE;
there is no wiring change or ATtiny/GAL/CPLD programming. Restart after updating.
Exact staged identities are in [CODE_AUDIT_MANIFEST.csv](CODE_AUDIT_MANIFEST.csv).

## 1. Boot and restored palette

Confirm normal readable boot text and an `A:\>` prompt. Before starting a game
or changing the palette, run:

```
VERA VRAM DUMP $1FBF0 16
```

Expect this final palette row, rather than all zeros:

```
$01FBF0: 3C 0F 01 02 03 04 04 06 06 08 08 0A 09 0C 0B 0F
```

Both ROMs already reserved the whole 512-byte palette; restoring it adds no
ROM data space. The emulator checks all 512 uploaded bytes on both CPUs.

## 2. Utility round trip and numeric output

Use these scratch names only if they are free on your card. Run the block one
line at a time (or paste with the terminal's working pacing setting):

```
ECHO AUDIT OK >AUDIT.TXT
COPY AUDIT.TXT AUDITCP.TXT
MOVE AUDITCP.TXT AUDITMV.TXT
TYPE AUDITMV.TXT
DIR AUDIT*.TXT
LABEL /V
```

Expect `AUDIT OK`, two files (`AUDIT.TXT` and `AUDITMV.TXT`, no `AUDITCP.TXT`),
each 9 bytes, and readable numeric Total/Free/Used media sizes. No label is
changed by `/V`. No errors or reset should occur. The emulator runs this same
round trip with the rebuilt utilities on disposable SD images; exhaustive
mutation/error/cancellation combinations remain automated tests.

## 3. Shared save module

Run `BASIC`, and at `Ready` enter:

```
LOAD "BASIC/LEARN/PERSIST.BAS"
SAVE "AUDSAVE.BAS"
BYE
```

At the shell run `BASIC AUDSAVE.BAS`; expect `ANSWER=42` again. This exercises
the same rebuilt save module used by BASIC, VI and GAMECFG; those other callers
already pass focused emulator checks and need no separate hardware rerun here.

Optional cleanup: `DEL AUDIT*.TXT`, then `DEL AUDSAVE.BAS`.
Report the CPU and the failing check, or simply that all three passed.
