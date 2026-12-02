# BASIC documentation and evidence

## Current language and release scope

- [Language reference](BASIC_REFERENCE.md): syntax, behavior, limits and examples.
- [Compatibility matrix](BASIC_COMPATIBILITY.md): implemented and remaining features.
- [Release checklist](BASIC_RELEASE_CHECKLIST.md): finite integer-release gates.
- [Language plan](BASIC_PLAN.md): broader future work.
- [Build/run guide](../../src/apps/basic/README.md) and
  [test guide](../../tests/basic/README.md).

## Performance and acceptance reports

- [Parser calling conventions and token matching](CALL_CONVENTION.md): combined
  optimization for both CPUs, code/stack budgets and three focused hardware checks;
  accepted on both boards.
- [Shared lexer code-space recovery](CODE_SPACE.md): per-overlay savings,
  exhaustive byte checks, runtime tradeoffs and hardware steps; accepted on both boards.
- [Numeric array writes in the engine](ARRAY_WRITE.md): shared C copy reduction,
  performance tradeoffs and hardware checks; accepted on both boards.
- [Shared module transitions](MODULE_TRANSITIONS.md): measured copy paths and
  the next numeric-array assignment experiment; no guest binary changes.
- [6502 resident bank-copy loop](BANK_COPY_6502.md): C optimization, measurements
  and hardware checks; accepted on 6502 hardware.
- [Z80 restore buffer](BASIC_RESTORE_BUFFER.md): hardware-accepted optimization,
  measurements, manifest and per-case results.
- [Warm bank-copy/interpreter profile](BASIC_WARM_PROFILE.md): baseline counters
  and next experiments.
- [Sector-aligned overlay reads](OVERLAY_READ_PERFORMANCE.md): accepted cold-load
  optimization and its CSV evidence.
- [Input retention and stack performance](INPUT_STACK_PERFORMANCE.md): input
  transport, shared file-service and BASIC retention work, with package manifests
  and results. This report includes earlier failed candidates as historical evidence.
- [Initial release evidence](BASIC_RELEASE_EVIDENCE.md): historical frozen sweep
  and cancellation follow-up; later reports supersede its retained failures.

CSV manifests, measurements and results are kept beside their reports. Generated
binaries and full test logs remain under `output/`.

Current priorities and acceptance boundaries are maintained in
[NEXT_WORK](../NEXT_WORK.md) and [WORK_STATUS](../WORK_STATUS.md).
Shared [overlay architecture](../APP_OVERLAYS.md), [media services](../APP_MEDIA.md)
and [memory layout](../MEMORY_LAYOUT.md) remain in the platform documentation.
