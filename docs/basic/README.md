# BASIC documentation and evidence

- [Loading/transfer batch](completed/TRANSFER_BATCH.md): shared CRC and bounded engine prefix restores; automatic checks and CACHECHK.BAS pass on both physical systems by user report, 2026-12-06; no checks remain.

- [Engine atom fast path](completed/ENGINE_ATOMS.md): measured scalar improvement with explicit code-size costs; ATOMCHK.BAS passed on both systems by user report, 2026-12-06; no checks remain.

## Running the programs

The [SD library and file guide](../../assets/basic/README.md) lists every
program by purpose. From the card root try
`BASIC BASIC/LEARN/COUNT.BAS` for a first example,
`BASIC BASIC/DEMOS/CAPS.BAS` for board features and
`BASIC BASIC/TESTS/READCHK.BAS` for a two-file check.

## Current language and release scope

Format 29 adds fractional RND and bounded sequential APPEND. See the
[compatibility notes](BASIC_COMPATIBILITY.md#runtime-29) for older source
that used RND with an integer limit. Copy all twelve matching runtime files
from the correct CPU folder when installing an update.

- [Language reference](BASIC_REFERENCE.md): syntax, behavior, limits and examples.
- [Compatibility matrix](BASIC_COMPATIBILITY.md): implemented and remaining features.
- [Release checklist](completed/BASIC_RELEASE_CHECKLIST.md): finite integer-release gates.
- [Ordered non-audio backlog](BASIC_NEXT_WORK.md): remaining features, release
  closure and ongoing performance/code-sharing work.
- [Language plan](BASIC_PLAN.md): broader future work.
- [Build/run guide](../../src/apps/os/basic/README.md) and
  [test guide](../../tests/basic/README.md).

## Recent accepted audits

- [Parser/module audit](PARSER_CODE_AUDIT.md): boundary-wrapper cleanup and
  measured reuse/ownership decisions, with automatic validation complete.
- [Retained-input audit](INPUT_CODE_AUDIT.md): loss precedes fresh state and
  bank-read faults report loss immediately. Both-compiler and focused emulator
  checks pass; committed with the VI audit batch, no mandatory hardware repeat.

[Shared PSG effects](../completed/PSG_EFFECTS.md): BASIC EFFECT/FRAME and native SFXDEMO are implemented and hardware-accepted on both CPUs (all four focused checks, 2026-12-03). The previous integer milestone below remains accepted.

[Scrolling and sprite resources](completed/GRAPHICS_RESOURCES.md) passed GFXCHK.BAS on both systems (2026-12-02). The selected integer BASIC milestone is complete, including math and audio cleanup/recovery. Shared timed PSG effects are also accepted; no hardware checks remain for this batch.

[Session/parser and loader recovery](completed/SESSION_SPACE.md) is complete with automated validation. No new hardware scenario; the [active priorities](BASIC_NEXT_WORK.md#near-term-priority-user-direction-2026-12-02) now include ongoing performance/memory work; shared PSG integration, small additions, scrolling and sprites are accepted.

- [Bitmap entry and faster clears](completed/SCREEN_CLEAR.md): hardware-accepted; retained as historical evidence.

## Recent accepted work

- [Sequential read channels](completed/READ_CHANNELS.md): OPEN/CLOSE, LINE INPUT and EOF; READCHK.BAS passed on both systems (2026-12-02).

- [Command dispatch recovery](completed/COMMAND_DISPATCH.md): engine space recovered and
  CMDCHK.BAS passed on both systems (2026-12-02).

- [FILES and shared parser recovery](completed/FILE_SERVICES.md): FILECHK.BAS passed on
  both physical systems (2026-12-02).

- [String DATA/READ](completed/STRING_DATA.md): mixed typed data and existing scalar/array
  destinations; STRDATA.BAS passed on both systems (2026-12-02).

- [Current batch and six hardware scenarios](completed/BASIC_VALIDATION_BATCH.md): string
  performance, graphical PRINT/LOCATE, four sprite instances, native reuse and
  compiler artifact containment. This is the accepted historical batch guide.

- [String placement and shared comparisons](completed/STRING_PLACEMENT.md): accepted
  performance milestone, code/cycle tradeoffs and scripted batch checks.

## Evidence and archives

- [Completed milestones](completed/README.md): accepted performance/input work
  and completed host profiles, with their manifests, results and measurements.
- [Initial release evidence](completed/BASIC_RELEASE_EVIDENCE.md): historical frozen sweep
  and cancellation follow-up. Retained failures are superseded by later reports;
  the selected integer release checklist is complete.

Completed reports are archived, not deleted. Keep references, compatibility,
plans and open release gates here. Only move a bounded milestone after its
implementation and required acceptance are complete; keep its CSV evidence
beside it. Historical hardware procedures are not recurring test requests.

Current priorities and acceptance boundaries are maintained in
[NEXT_WORK](../NEXT_WORK.md) and [WORK_STATUS](../WORK_STATUS.md).
Shared [overlay architecture](../sdk/APP_OVERLAYS.md), [media services](../sdk/APP_MEDIA.md)
and [memory layout](../MEMORY_LAYOUT.md) remain in the platform documentation.
