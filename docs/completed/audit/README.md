# Completed audit batches

These reports retain their original revision, measurements and scoped acceptance.
The [repository-wide audit](../../audit/CODE_AUDIT.md) records remaining coverage;
archiving a bounded batch does not close that wider scope.

| Batch | Report and evidence |
| --- | --- |
| Initial code/attribution work | [Hardware handoff](CODE_AUDIT_HARDWARE.md), [manifest](CODE_AUDIT_MANIFEST.csv) |
| ATtiny recovery | [SNES](ATTINY_SNES_RECOVERY.md), [combined keyboard/mouse/input recovery](ATTINY_INPUT_RECOVERY.md) |
| FAT mutations | [Review](FAT_MUTATION_REUSE.md), [results](FAT_MUTATION_RESULTS.csv), [timings](FAT_MUTATION_TIMING.csv) |
| VI and SDK media | [VI lifecycle/text buffer](VI_CODE_AUDIT.md), [media/resource ownership](SHARED_MEDIA_AUDIT.md) |
| Resource EOF | [Recovery](RESOURCE_EOF_RECOVERY.md), [manifest](RESOURCE_EOF_MANIFEST.csv) |
| 6502 runtime provenance | [Reconstruction](RUNTIME_6502_PROVENANCE.md), [linked objects](RUNTIME_6502_LINKED.csv) |

Current source and later manifests can supersede an archived binary. Follow the
new change's validation instructions; do not repeat all these hardware checklists.
