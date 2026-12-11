# Completed audit batches

These reports retain their original revision, measurements and scoped acceptance.
The [repository-wide audit](../../audit/CODE_AUDIT.md) is complete with explicit
review levels. Unresolved external facts remain in THIRD_PARTY.md; archiving
a completed investigation does not establish missing permissions.

| Batch | Report and evidence |
| --- | --- |
| Initial code/attribution work | [Hardware handoff](CODE_AUDIT_HARDWARE.md), [manifest](CODE_AUDIT_MANIFEST.csv) |
| ATtiny recovery | [SNES](ATTINY_SNES_RECOVERY.md), [combined keyboard/mouse/input recovery](ATTINY_INPUT_RECOVERY.md) |
| FAT mutations | [Review](FAT_MUTATION_REUSE.md), [results](FAT_MUTATION_RESULTS.csv), [timings](FAT_MUTATION_TIMING.csv) |
| VI and SDK media | [VI lifecycle/text buffer](VI_CODE_AUDIT.md), [media/resource ownership](SHARED_MEDIA_AUDIT.md) |
| Resource EOF | [Recovery](RESOURCE_EOF_RECOVERY.md), [manifest](RESOURCE_EOF_MANIFEST.csv) |
| 6502 runtime provenance | [Reconstruction](RUNTIME_6502_PROVENANCE.md), [linked objects](RUNTIME_6502_LINKED.csv) |
| Provenance and maintenance, 2026-12-11 | [Completed investigation and validation](PROVENANCE_REVIEW.md), [offline identity manifest](PROVENANCE_FILES.csv); missing external facts remain explicit |

Current source and later manifests can supersede an archived binary. Follow the
new change's validation instructions; do not repeat all these hardware checklists.
