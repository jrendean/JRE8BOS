# BASIC initial release checklist

Scope defined 2026-11-29. This is the first portable **integer BASIC release**
for the current 10 MHz 6502 and Z80 systems. It does not close the broader
[general-purpose language plan](BASIC_PLAN.md). Exact shipped semantics remain
in [BASIC_REFERENCE.md](BASIC_REFERENCE.md), summarized by the
[compatibility matrix](BASIC_COMPATIBILITY.md).

## Required feature scope

- [x] Interactive direct mode and BASIC file execution, defined exit status,
  numbered source editing, LIST/NEW/RUN/BYE and the VI/save/shell/run workflow.
- [x] Checked signed 16-bit integers, A..Z scalars, one-dimensional numeric
  arrays, integer arithmetic/comparisons and documented overflow/depth errors.
  Division truncates toward zero; no implicit real-number conversion.
- [x] A$..Z$, concatenation/comparison, all eight shipped string functions,
  one-dimensional string arrays and MID$ assignment, retaining 255-byte values.
- [x] Colon statements, REM, inline/nested IF/THEN/ELSE, GOTO, bounded
  GOSUB/RETURN and FOR/NEXT, END/STOP, integer DATA/READ/RESTORE and numeric/string INPUT.
- [x] ASCII LOAD/SAVE with failed-LOAD preservation, checked replacement,
  protected module names and documented variable/object lifecycles.
- [x] DEVICE and LED; retained keyboard/SNES/mouse/wheel input, bounded POLL/FRAME;
  SCREEN, bitmap primitives/palette, opaque TEXT and one-image SPRLOAD/SPRITE.
- [x] Checked raw SOUND/MUTE bindings with channel/argument validation and
  mute/display cleanup on completion, error and cancellation.
- [x] Cooperative Ctrl-C, retained ordinary input, no replay of a consumed
  cancellation, and shell recovery after graphics/resource failures.

These checks record implemented scope, not final release acceptance. Preserve
32,767 source bytes, 79-byte numbered lines, 255-byte strings, existing bounded
control/depth limits, the 512-byte production stack gate and public C interfaces.
Current peak storage is 14 banks/four catalog slots; changes require new measurements
and documentation. Deploy all eight matching format-13 files; no resident ABI growth.
The shared FWRITE retains header version 12 for VI compatibility. Initial
performance/stack/compression evidence is in [MEMORY_REVIEW.md](MEMORY_REVIEW.md);
the final-candidate and hardware gates below remain open.

## Remaining release gates

- [ ] Run and record one final candidate's thirteen simulator/native language
  fixtures, both-compiler media/resource checks and both-CPU guest acceptance.
  Include flow/I/O across banks, strings/arrays, maximum source, malformed files,
  missing/corrupt/wrong-CPU modules, allocation/I/O failures and cleanup.
  Use [the existing test entry points](../tests/basic/README.md); record the
  candidate revision and exact cases rather than implying every fault was tested.
  The [frozen-candidate sweep](BASIC_RELEASE_EVIDENCE.md) retains a 6502 80 Hz
  input-queue failure; keep this gate open until it has an explicit resolution.
- [x] Measure software and CPU stack high-water under representative deepest
  expressions, nested calls/loops, string/INPUT/READ, graphics/resource operations,
  LOAD/SAVE and error/Ctrl-C cleanup on both CPUs. Record remaining margin and
  coverage limits; observed use must stay inside the unchanged reservations.
  The broader function/depth cases leave 130 bytes of 6502 C stack and 26 bytes of
  Z80 system stack. See the candidate evidence for sampling limits and the
  post-cancellation-fix checks; retain the tight Z80 margin as ongoing work.
- [x] Publish reproducible cold/warm timing, module/SD/copy counts and code/BSS/
  bank measurements for the candidate. Explain regressions and known latency;
  preserve before/after workloads. Endless optimization is not a release gate.
  Format-13 measurements and reproduction commands are in
  [MEMORY_REVIEW.md](MEMORY_REVIEW.md) and the candidate evidence above.
- [ ] Repeat the documented hardware smoke on the same candidate on both boards:
  editing/save/reload, boundary arithmetic/arrays/strings, available input devices,
  graphics/text/sprite demos and cancellation/restart. Recent milestone acceptance
  is retained in WORK_STATUS, but is not a substitute for a candidate record.
- [x] Build the alternate audio amplifier and verify audible VERA PSG operation
  and mute/exit/error behavior. Register tests alone do not close this gate;
  use the confirmed [LM324AN/+5 V hookup](VERA_AUDIO_QUICKSTART.md), with the
  earlier investigation in [VERA_AUDIO_BRINGUP.md](VERA_AUDIO_BRINGUP.md).
  Both LM324 channels work by user report (2026-11-30), after a likely bad
  connection was corrected. Normal/error/Ctrl-C mute and recovery are accepted
  on Z80. This closes amplifier bring-up; CPU coverage remains separate below.
- [ ] Repeat the audible tone, normal/error/Ctrl-C mute and recovery checks on
  6502. Z80 acceptance does not establish the 6502 audio path.
- [ ] Check reference/matrix/examples against the candidate, publish matching
  SD packages and test instructions, refresh managed emulator images, and record
  known limitations and physical acceptance in WORK_STATUS. Mark this checklist
  complete only when the remaining gates have evidence.

## Explicitly later work

Real numbers/math and the trajectory example; multidimensional arrays/OPTION BASE;
string DATA/READ; file channels/random records; multiline IF, CONT, procedures and
unnumbered source; formatted output/graphical PRINT/LOCATE; multiple sprite images,
sizes and tile/resource formats; timed PSG effects, PCM/music; LCD/RTC language
bindings; a BASIC IDE or EDIT; historical dialect/tokenized-file compatibility and
future CPU ports. None is silently required to close this initial integer release.

Comparing alternative interpreters remains useful feasibility research, not a
mandatory rewrite before this release. Future language releases may extend the
numeric contract. Performance, memory reduction and code-sprawl review continue
after release, using measured bottlenecks and hardware evidence.
