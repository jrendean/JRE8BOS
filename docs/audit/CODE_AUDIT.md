# Repository-wide reuse, attribution and readability audit

2026-12-06: **bounded source audit complete; final batch hardware acceptance passed on both systems by user report (`807f773`).** [Closeout](CODE_AUDIT_FINAL.md), [per-file identities and review levels](CODE_AUDIT_COVERAGE.csv),
[findings](CODE_AUDIT_FINDINGS.md) and [deployment manifest](CODE_AUDIT_FINAL_MANIFEST.csv)
are the authoritative records. Inventory generation is not itself a review.

The scope includes ROM/stage/OS, all apps/SDK/BASIC/VI/games/audio, drivers/FAT,
both CPU backends and assembly/layouts, ATtiny, maintained GAL/CPLD equations,
emulator core/device/frontend integration, tooling/generators, examples/tests,
vendored notices, generated artifacts and contributor documentation. Every
maintained area now has a disposition; continuing review is a standing rule,
not a claim that no further defect or optimization can exist.

## Completed deliverables

- [x] Inventory source identities and record actual review levels and exclusions.
- [x] Review semantic duplication, dead wrappers/state, unsafe bounds, ownership,
  error/cleanup paths and unnecessary linked work; classify retained differences.
- [x] Fix confirmed issues through existing shared contracts and thin adapters.
- [x] Measure fresh before/after linked costs and preserve memory/placement gates;
  distinguish correctness changes from demonstrated performance improvements.
- [x] Record external sources, conceptual inspiration, specifications, vendor
  notices and explicit unresolved origins. Unknown licenses remain unknown.
- [x] Review comments/contracts and contributor navigation so humans can follow
  the system without chat history or an AI assistant.
- [x] Complete the [language/framework disposition](CODE_AUDIT_TECHNOLOGY.md):
  retain guest C/private kernels and one C emulator core; specify bounded future
  C#, Rust and Wasm prototype gates without inventing benchmark results.
- [x] Reorganize documentation by subject and archive accepted bounded evidence.
- [x] Make economical, change-specific automatic and hardware validation a rule
  in [DEVELOPMENT](../DEVELOPMENT.md) and [CODEX_NOTES](../CODEX_NOTES.md).
- [x] Accept the final ROM/SD batch on physical boards using only the
  [five scoped checks](CODE_AUDIT_FINAL.md#focused-physical-handoff).

## Evidence retained from earlier slices

Earlier reports retain their original acceptance scope and identities:

- [MODPLAY review](../completed/audio/MODPLAY_OPTIMIZATION.md) and
  [PCM hard scrub](../completed/audio/PCM_PERFORMANCE.md).
- [SIEVE benchmark and independent/native contracts](../performance/SIEVE.md).
- [Initial hardware-accepted audit](../completed/audit/CODE_AUDIT_HARDWARE.md),
  [FAT mutation reuse](../completed/audit/FAT_MUTATION_REUSE.md) and
  [6502 runtime provenance](../completed/audit/RUNTIME_6502_PROVENANCE.md).
- [ATtiny recovery](../completed/audit/ATTINY_INPUT_RECOVERY.md) and
  [SNES recovery](../completed/audit/ATTINY_SNES_RECOVERY.md).
- [VI/text lifecycle](../completed/audit/VI_CODE_AUDIT.md),
  [BASIC parser/ownership](../basic/PARSER_CODE_AUDIT.md),
  [BASIC retained input](../basic/INPUT_CODE_AUDIT.md),
  [shared media](../completed/audit/SHARED_MEDIA_AUDIT.md) and
  [resource EOF recovery](../completed/audit/RESOURCE_EOF_RECOVERY.md).

Known provenance questions are tracked in [THIRD_PARTY](../../THIRD_PARTY.md).
They do not authorize guessing terms, removing notices or claiming all licensing
questions are resolved. Generated fitter outputs are recorded artifacts, not a
new electrical/fuse-equivalence certification. Pinned external CPU cores have
integration/provenance review, not a new audit of every upstream implementation.

## Reproduction and ongoing rule

Run `scripts/audit_source.ps1` to regenerate ignored inventory/clone candidates
under `output/experiments/code-audit`; compare them with the tracked dispositions.
The closeout records exact commands/logs, measured costs and limitations. Keep
historical manifests frozen; each future change receives its own evidence.

Search before implementing, share behavior when contracts agree, measure the
linked cost on each constrained CPU, retain independent test oracles and CPU bus
differences, and explain unusual ownership/timing/banking decisions. Use the
smallest relevant fixtures while iterating. Expand validation after relevant
changes/failures, rather than repeatedly running every old suite. Emulator
feature work remains paused; this audit does not authorize a rewrite.
