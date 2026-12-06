# Documentation review

2026-12-05 refresh: 51 guides/reports and their evidence moved into subject
folders or completed batches; docs root now has 16 shared references/indexes.
The [documentation index](../README.md) covers SDK, apps, games, audio, hardware,
toolchains, performance and audit navigation. Updated repository links and
source/tool references; no stale full paths to moved documents remain.
Completed reports retain historical acceptance, and unfinished audit coverage
stays active. Local Markdown link targets pass validation. This reorganization
changes no deployment artifact and requires no hardware test.

Historical documentation-review snapshot. Use [the documentation index](../README.md) for current locations and [work status](../WORK_STATUS.md) for later acceptance. This snapshot does not reopen its old test requests.

2026-12-02 refresh: selected integer BASIC gates and stereo/BASIC audio cleanup are accepted on both systems. Completed release checklist/evidence and bitmap-clear report now live under basic/completed. Shared PSG core/tests are local and ready for later consumer integration. Current guides/backlogs are reconciled; earlier review notes below are historical. The local MOD corpus belongs in tests/fixtures/mod/local (Git-ignored, never automatically staged).

2026-12-01: BASIC language/release guides, input-performance and retention
evidence, and overlay-read reports are grouped under [basic](../basic/README.md).
Repository links and filename references are updated for the new locations;
shared platform architecture guides remain at this level.

Repository-owned Markdown was inventoried across the root guides, docs/wiring,
app/firmware guides, test guides and emulator documentation. Generated output
and vendored third-party documentation are excluded from edits. This is a status,
deployment-instruction and link cleanup; it does not establish new hardware
acceptance, complete future features or rerun unchanged software suites.

2026-12-02 verification: scanned 98 repository-owned Markdown files and checked 558 local link targets; all resolve after archival. Completed BASIC release checklist/evidence CSVs and SCREEN_CLEAR report moved together. Active references, standing performance/memory/code-sharing work and genuinely open platform investigations stay outside completed folders. Earlier dated hardware requests are historical; no new hardware run is requested by this documentation refresh.

## Current navigation and status

- [NEXT_WORK.md](../NEXT_WORK.md): quick wins, remaining product/platform work,
  shared foundations and the standing performance/memory/code-size workstream.
- [WORK_STATUS.md](../WORK_STATUS.md): accepted implementation/hardware boundaries.
- [COMPLETED.md](../COMPLETED.md): accepted milestones and completed-plan index.
- [ROADMAP.md](../ROADMAP.md): concise current directions followed by clearly
  labelled historical design and budget snapshots. Old prototype checkboxes
  and byte counts do not override current code, maps or acceptance reports.

## Completed material archived

| Material | Location / disposition |
| --- | --- |
| Current-board banking plan | Moved from wiring/complete to [completed/MEMORY_BANKING_GAL_PLAN.md](MEMORY_BANKING_GAL_PLAN.md); both CPU integrations are accepted. Later workspace/cache work stays active. |
| Finished input-recovery investigation | Extracted the intermediate diagnostic log from WORK_STATUS into [completed/INPUT_RECOVERY_LOG.md](INPUT_RECOVERY_LOG.md); accepted result remains in the active index. Historical hashes/flash requests are superseded. |
| Existing completed plans | 6502 bring-up, adapter, keyboard, SNES and RTC remain indexed in [completed/README.md](README.md). |

Reference guides stay at stable paths: ABI, architecture, SDK, memory layout,
BASIC reference, VI usage, current GAL decode and CPLD programming instructions.
Their implementation can be complete while the reference remains actively used.
CTRL_C_PLAN and MEMORY_REVIEW retain genuinely open follow-ups. Retired GPIO-SD
and superseded low-I/O proposals remain labelled history in wiring/complete;
they are not relabelled as accepted implementations. VERA wiring/investigation
notes remain active because firmware, transfer or audio questions are open.

## Corrections made

- Updated BASIC deployment instructions to all eight matching private format-12
  files and the fourteen-bank peak; distinguished fixed frontend, source/cache
  reservation and optional value objects. Kept older performance measurements
  explicitly historical. Corrected broken test command spellings and prose.
- Reconciled implemented shared capability/input/action/frame/bitmap/PSG/session
  services and VI's accepted initial workflow with old proposal checklists.
  BASIC, standalone EDIT and the complete game are not marked complete.
- Retained ongoing BASIC slowness, code/memory-sprawl review and general
  optimization as a standing responsibility with bounded measured improvements.
  Build gates, stack measurements, emulated cycles and physical timing are
  distinct kinds of evidence.
- Recorded the user's explicit audio update: alternate amplifier still needs
  building, then physical VERA PSG testing. Automated PSG register/cleanup
  checks are not audible acceptance.
- Closed the programming feasibility decision: existing CPLD JTAG header is
  sufficient; no on-board GAL implementation. ATtiny reset/routing/ownership/
  recovery and staged read-only/write requirements are documented for later.
- Removed superseded firmware retest instructions from the current adapter
  guide while preserving the accepted technical behavior and historical log.
- Kept emulator feature work paused. Added the role of reproducible hardware
  performance/I/O/trace measurements as potential accuracy evidence without
  promoting emulator fidelity merely because guest programs get faster.

## Scope retained after review

| Document group | Disposition |
| --- | --- |
| Root README/Getting Started; architecture/ABI/SDK/development; BASIC/media/overlay/memory references | Current deployment/status corrected where needed; operational references retained. CODEX_NOTES remains the development-guide alias. |
| BASIC/game/software plans, Ctrl-C, memory review, VERA investigations, work/roadmap/completion indexes | Accepted slices separated from remaining work; future features and unresolved physical evidence remain open. |
| AVR guide, input firmware and completed hardware plans | Accepted main pin map retained; future ISP is explicitly deferred. Old diagnostic evidence archived. |
| Wiring/backplane, interrupt architecture, planned toolchains and 6809/8088/68000 bring-up | Remain future/hardware plans. No new CPU port, backplane or resident IRQ implementation claimed. |
| Emulator README, implementation/accuracy/selection/pause and source-boundary guides | Existing checkpoint/reference material retained. Pause unchanged; guest testing does not resume model development. |
| BASIC/control/FAT test guides and boot smoke procedure | Procedures retained; BASIC command/package errors corrected, and current VI/audio/performance references added. |

Validation: check repository-local Markdown link targets and heading anchors,
including moved documents, and run git diff whitespace checks. External sources
and hardware measurements are not revalidated by a local documentation link pass.
