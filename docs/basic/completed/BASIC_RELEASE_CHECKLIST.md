# BASIC initial release checklist

Completed 2026-12-02: all selected gates below have recorded acceptance. Future language/audio features and ongoing optimization remain in [the active backlog](../BASIC_NEXT_WORK.md).

Scope defined 2026-11-29. This is the first portable **integer BASIC release**
for the current 10 MHz 6502 and Z80 systems. It does not close the broader
[general-purpose language plan](../BASIC_PLAN.md). Exact shipped semantics remain
in [BASIC_REFERENCE.md](../BASIC_REFERENCE.md), summarized by the
[compatibility matrix](../BASIC_COMPATIBILITY.md).

## Hardware validation scope

This is a finite release checklist, not a checklist to replay after each patch.
Reuse recorded hardware acceptance for unchanged behavior. Each change needs
only its smallest relevant physical check on CPU ports whose behavior or
compiler output changed; state the commands and expected output. Host-only
profiling and documentation changes need no hardware session. Automated
regressions cover the wider matrix. A final release check addresses remaining
acceptance gaps and interactions, rather than restarting every past milestone.
New CPU ports need their own initial bring-up; later patches use the same
change-specific approach. Audio hardware output is now confirmed on both CPUs (2026-12-02); math, graphics and initial audio acceptance are complete; timed PSG effects remain future feature work.

Audio update (2026-12-02): stereo output and BASIC END/error/Ctrl-C mute and recovery are accepted on both CPUs. All selected release gates below are complete.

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
  SCREEN, bitmap primitives/palette, opaque TEXT, explicit SCROLL and four-image SPRLOAD/SPRITE.
- [x] Checked raw SOUND/MUTE bindings with channel/argument validation and
  mute/display cleanup on completion, error and cancellation.
- [x] Cooperative Ctrl-C, retained ordinary input, no replay of a consumed
  cancellation, and shell recovery after graphics/resource failures.

These checks record implemented scope, not final release acceptance. Preserve
32,767 source bytes, 79-byte numbered lines, 255-byte strings, existing bounded
control/depth limits, the 512-byte production stack gate and public C interfaces.
Current peak storage is 14 banks/four catalog slots; changes require new measurements
and documentation. Deploy all eight matching format-14 files; no resident ABI growth.
The shared FWRITE retains header version 12 for VI compatibility. Initial
performance/stack/compression evidence is in [MEMORY_REVIEW.md](../../completed/performance/MEMORY_REVIEW.md);
the final-candidate and hardware gates below remain open.

## Remaining release gates

- [x] Run and record one final candidate's thirteen simulator/native language
  fixtures, both-compiler media/resource checks and both-CPU guest acceptance.
  Include flow/I/O across banks, strings/arrays, maximum source, malformed files,
  missing/corrupt/wrong-CPU modules, allocation/I/O failures and cleanup.
  Use [the existing test entry points](../../../tests/basic/README.md); record the
  candidate revision and exact cases rather than implying every fault was tested.
  The [frozen-candidate sweep](BASIC_RELEASE_EVIDENCE.md) retains a 6502 80 Hz
  input-queue failure. The format-14 retention follow-up adds continuous 3000-report
  and forced-overflow checks; see INPUT_STACK_PERFORMANCE.md. Its final sweeps are
  complete: 126/126 frozen guests pass, with all 70 module faults. See the
  [candidate manifest/results and coverage](INPUT_STACK_PERFORMANCE.md).
  The aligned-reader follow-up also passes all 126 frozen cases and both
  compiler boundary fixtures; see [the newer candidate](OVERLAY_READ_PERFORMANCE.md).
  The user confirms its supplied CONTROLS, SAVE/reload and INPUT Ctrl-C/retry
  checks pass on both CPUs (2026-12-01).
  Package-specific hardware acceptance remains below.
- [x] Measure software and CPU stack high-water under representative deepest
  expressions, nested calls/loops, string/INPUT/READ, graphics/resource operations,
  LOAD/SAVE and error/Ctrl-C cleanup on both CPUs. Record remaining margin and
  coverage limits; observed use must stay inside the unchanged reservations.
  The initial sweep leaves 130 bytes of 6502 C stack and 26 bytes of Z80 system
  stack. The [C follow-up](INPUT_STACK_PERFORMANCE.md) increases observed Z80
  margin to 63 bytes across its focused cases. Retain stack use as ongoing work;
  neither sample establishes a worst-case bound.
- [x] Publish reproducible cold/warm timing, module/SD/copy counts and code/BSS/
  bank measurements for the candidate. Explain regressions and known latency;
  preserve before/after workloads. Endless optimization is not a release gate.
  Format-13 measurements and reproduction commands are in
  [MEMORY_REVIEW.md](../../completed/performance/MEMORY_REVIEW.md) and the candidate evidence above.
- [x] Repeat the supplied format-14 input/performance hardware checks on both
  boards. The user confirms all steps pass on 6502 and Z80 (2026-11-30): raw
  input, CONTROLS movement/wheel/buttons/reset/exit, numeric/depth checks,
  array SAVE/reload and INPUT Ctrl-C/retry. See [the archived input report](INPUT_STACK_PERFORMANCE.md).
- [x] Reconcile graphics/text/sprite and editor acceptance with the final package.
  The user confirms the six-scenario batch passes on both CPUs (2026-12-02),
  including graphical PRINT/LOCATE, four sprite instances and a native consumer.
  VI and its shared writer are byte-identical to the accepted editor package;
  reuse that earlier acceptance. Later changes receive focused checks.
- [x] Build the alternate audio amplifier and verify audible VERA PSG operation
  and mute/exit/error behavior. Register tests alone do not close this gate;
  use the confirmed [LM324AN/+5 V hookup](../../audio/VERA_AUDIO_QUICKSTART.md), with the
  earlier investigation in [VERA_AUDIO_BRINGUP.md](../../completed/audio/VERA_AUDIO_BRINGUP.md).
  Both LM324 channels work by user report (2026-11-30), after a likely bad
  connection was corrected. Normal/error/Ctrl-C mute and recovery are accepted
  on Z80. This closes amplifier bring-up; CPU coverage remains separate below.
- [x] Repeat the audible tone, normal/error/Ctrl-C mute and recovery checks on
  6502. Both left/right output paths are now confirmed (2026-12-02); the user also confirms the BASIC normal/error/Ctrl-C/recovery fixtures pass on both systems (2026-12-02).
  Initial BASIC audio acceptance is complete; resume remaining shared sound features after the graphics batch.
- [x] Check reference/matrix/examples against the candidate, publish matching
  SD packages and test instructions, refresh managed emulator images, and record
  known limitations and physical acceptance in WORK_STATUS. Mark this checklist
  complete only when the remaining gates have evidence.

- [x] GFXCHK.BAS passed on both CPUs by user report (2026-12-02), accepting explicit bitmap scrolling and four sprite images. All gates for this selected integer BASIC milestone are now complete; future features remain separate.

## Explicitly later work

Real numbers/math and the trajectory example; multidimensional arrays/OPTION BASE;
write/append channels/random records; multiline IF, CONT, procedures and
unnumbered source; richer formatted output and automatic scrolling; further sprite
sizes and tile/resource formats; timed PSG effects, PCM/music; LCD/RTC language
bindings; a BASIC IDE or EDIT; historical dialect/tokenized-file compatibility and
future CPU ports. None is silently required to close this initial integer release.

Graphical PRINT/LOCATE is implemented and accepted. String DATA/READ is also
implemented and accepted on both systems; see its [bounded hardware check](STRING_DATA.md). Neither
is still an unimplemented language proposal.

Comparing alternative interpreters remains useful feasibility research, not a
mandatory rewrite before this release. Future language releases may extend the
numeric contract. Performance, memory reduction and code-sprawl review continue
after release, using measured bottlenecks and hardware evidence.
