# BASIC documentation and evidence

## Current language and release scope

- [Language reference](BASIC_REFERENCE.md): syntax, behavior, limits and examples.
- [Compatibility matrix](BASIC_COMPATIBILITY.md): implemented and remaining features.
- [Release checklist](BASIC_RELEASE_CHECKLIST.md): finite integer-release gates.
- [Ordered non-audio backlog](BASIC_NEXT_WORK.md): remaining features, release
  closure and ongoing performance/code-sharing work.
- [Language plan](BASIC_PLAN.md): broader future work.
- [Build/run guide](../../src/apps/basic/README.md) and
  [test guide](../../tests/basic/README.md).

## Current follow-up

[Scrolling and sprite resources](GRAPHICS_RESOURCES.md) pass automated checks on both CPUs. Only GFXCHK.BAS remains for hardware acceptance. Math and BASIC audio cleanup/recovery are accepted on both systems; do not repeat them.

[Session/parser and loader recovery](completed/SESSION_SPACE.md) is complete with automated validation. No new hardware scenario; the [active priorities](BASIC_NEXT_WORK.md#near-term-priority-user-direction-2026-12-02) focus on small additions, scrolling and sprites.

- [Bitmap entry and faster clears](SCREEN_CLEAR.md): hardware-accepted; retained as historical evidence.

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
- [Initial release evidence](BASIC_RELEASE_EVIDENCE.md): historical frozen sweep
  and cancellation follow-up. Retained failures are superseded by later reports;
  the overall release checklist remains open.

Completed reports are archived, not deleted. Keep references, compatibility,
plans and open release gates here. Only move a bounded milestone after its
implementation and required acceptance are complete; keep its CSV evidence
beside it. Historical hardware procedures are not recurring test requests.

Current priorities and acceptance boundaries are maintained in
[NEXT_WORK](../NEXT_WORK.md) and [WORK_STATUS](../WORK_STATUS.md).
Shared [overlay architecture](../APP_OVERLAYS.md), [media services](../APP_MEDIA.md)
and [memory layout](../MEMORY_LAYOUT.md) remain in the platform documentation.
