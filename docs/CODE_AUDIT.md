# Repository-wide reuse and technology audit

Requested 2026-12-02. Status: in progress; the full audit and resulting fixes are
not complete. This work runs alongside bounded feature delivery, with separate
commits for independently reviewable findings. It does not authorize an emulator
rewrite or resume paused emulator feature development.

The current [coverage and findings ledger](CODE_AUDIT_FINDINGS.md) records the
repository inventory, attribution work, fixes, size measurements and remaining
manual scope against `a0dcf23`. Reproduce the inventory with
`powershell -File scripts/audit_source.ps1`; generated clone matches are review
candidates, not automatic evidence of defects.

First review slice: [MODPLAY optimization and backing services](MODPLAY_OPTIMIZATION.md),
2026-12-04. Its coverage/decision ledger includes engine, mixer, transport,
resources, relevant resident bank/FAT/text/input paths and native kernels.
Buffer reuse, gain-table tradeoffs, direct bank reads and a compiler EOF-check
correction are included in the current change; software evidence and scoped
hardware status remain in MODPLAY_RESULTS.csv. This does not close the broader
all-code reuse/technology audit.

Second bounded slice: [PCM hard scrub](PCM_PERFORMANCE.md), 2026-12-04,
reviewed against `73612e0`: common engine/mixer/UI/preparation/resource paths,
both native kernels, Z80 transport, shared bank transfer/copy and build placement.
The ledger records consolidation, intentional duplication of native kernels and
independent oracles, memory/speed tradeoffs and rejected experiments. Shared
validation remains authoritative; no private filesystem or mapper is added.
This still does not close the all-code audit or authorize a framework rewrite.
Third bounded slice: [SIEVE](SIEVE.md), 2026-12-04, against `e2a1e91`.
New C/native kernels document conceptual Primes attribution, independent implementation, register ownership and timing limits. Existing frame/VERA/input/marker/fixture helpers are reused. Two app-only compiler profiles are measured without changing global defaults. This does not constitute the all-code attribution/readability audit or an emulator rewrite.

## Scope and deliverables

2026-12-05 [resource EOF follow-up](RESOURCE_EOF_RECOVERY.md), baseline `dc63f6f`:
A24 is reproduced and fixed through existing services, without a new ABI or
workspace. Both-CPU constrained native playback and independent compiler
fixtures pass; the report records deployment hashes and code/alignment cost.
Remaining app/SDK and repository-wide coverage stays open.

2026-12-05 [shared media/resource review and commit boundary](SHARED_MEDIA_AUDIT.md):
the VI/parser/input audit batch is committed with its focused evidence. A23
records retained SDK contracts; A24 tracks resource EOF under bank exhaustion.
The repository-wide audit and remaining manual app/emulator/tooling/logic review
remain open.

2026-12-05 bounded [BASIC retained-input/device-state slice](basic/INPUT_CODE_AUDIT.md):
fix local loss ordering and immediate retained-bank read-fault reporting, preserving
the shared SDK reducer and bounded capture. A21–A22 record both-compiler regressions,
six focused emulator cases, final frontend hashes and remaining media/resource scope.

2026-12-05 bounded [BASIC parser/ownership slice](basic/PARSER_CODE_AUDIT.md):
review engine/value/preparation/string/I/O/memory and related module/storage
ownership; remove two redundant boundary wrappers, and record why a larger
line-parser consolidation was rejected on both CPUs. A19–A20 retain explicit
coverage limits and measured size/validation evidence.

2026-12-05 bounded [VI lifecycle/text-buffer slice](VI_CODE_AUDIT.md), against
`69245d7`: all VI source/header files, shared text buffer and fixture build reuse;
BASIC startup/cleanup checked for the corresponding cached-launch issue. A16–A18
record fixes, fresh costs and both-CPU automatic/guest evidence. Broader BASIC
parser/module and other app coverage remains open.

Inventory **all maintained code**: ROM/stage/system, apps and overlays, drivers,
CPU backends and assembly, ATtiny firmware, GAL/CPLD sources, emulator cores,
devices/frontends, build/tooling scripts, generators and tests. Account for
vendored code, generated output and third-party licenses too; distinguish their
provenance from project-owned implementations before proposing changes.

- [x] Produce a coverage inventory by area, including reviewed paths/revision,
  reviewer, exclusions and remaining scope. A spot check is not the whole audit.
- [ ] Find copied logic and redundant wrappers, parsers, conversions, protocols,
  tables, error/cleanup paths, buffers, state and build recipes. Compare behavior
  and lifetime, not just similar text. Inspect unnecessary linked code and data.
- [ ] Classify each finding: consolidate, remove, generate from a common source,
  or retain with a documented reason. Intentional CPU bus differences, isolated
  overlay copies and independent test oracles are not automatically defects.
- [ ] Fix confirmed redundancy in bounded changes, with shared interfaces and
  existing OS/SDK services preferred where appropriate. Record paths, rationale,
  consumers and validation for every fix or deliberate exception.
- [ ] Measure effects on code/BSS/stack/banks, runtime and dependencies as relevant.
  Preserve public contracts, cancellation/error behavior and future CPU ports.
  Do not trade away scarce guest memory for an abstraction without evidence.
- [ ] Complete the language/framework review below, and document keep/change/
  prototype decisions. No change is a valid outcome when justified.
- [ ] Update architecture, SDK, contributor navigation and change evidence so
  another developer can reproduce the result without chat history or an AI tool.

Use one findings ledger with: ID, area/paths, duplicated responsibility, existing
candidate for reuse, intended consumers, decision, cost/risk, evidence, fix commit
and status. Link that ledger here when the first audit slice begins. Close the
whole audit only when every maintained area has a recorded disposition; keep
routine reuse review ongoing afterward.

## Source attribution and human readability

Requested 2026-12-04; extends the all-code audit, not just third-party vendored
files. Include borrowed, adapted and online-inspired implementations throughout
the scope above, including tests, scripts, generated-code inputs and assembly.

- [ ] Inventory external origins and distinguish copied/adapted code, conceptual
  inspiration, specifications and independently written implementations.
- [ ] Add appropriate source comments and/or a nearby README identifying the
  original author/project, direct source URL, revision/version when known,
  affected files/concepts and significant local adaptations. Preserve required
  copyright/license notices and check redistribution terms. A link alone does
  not replace a license obligation; do not guess missing provenance.
- [ ] Review every maintained area for comments that help a human understand
  the design: module purpose, algorithm, invariants, ownership/lifetime,
  memory/banking/ABI boundaries, hardware timing and nonobvious optimizations.
  Explain why constraints or unusual choices exist, without narrating every
  line or leaving stale comments that disagree with the implementation.
- [ ] Record reviewed paths, attribution/readability fixes, intentional gaps and
  unresolved provenance in the audit ledger. Update contributor navigation so
  another human can follow the source and reproduce results without Codex.

## Language and framework review

Evaluate guest and host software separately. Current C/assembly guest interfaces
and the C emulator remain the baseline until an explicit measured decision.
The user's preference for C# is an input to the host/tooling evaluation.

| Area | Candidates/questions to evaluate |
| --- | --- |
| Guest OS/apps/firmware | Keep portable C and narrow assembly where appropriate; evaluate alternatives only against actual target compilers, ABI, startup/runtime, code/stack/RAM limits and debugging support. Do not assume a host language can target these CPUs. |
| Emulator core/devices | Compare retaining C, bounded Rust components or another approach for correctness, memory-safety boundaries, deterministic cycles, CPU-core reuse, FFI cost, tests, toolchains and maintenance. Count remaining unsafe/native boundaries explicitly. |
| Desktop frontend/tools | Evaluate C#/.NET against the existing frontend for contributor familiarity, debugging, UI/audio integration, packaging and supported hosts. Prefer a thin frontend over duplicating a working emulation core. |
| Browser emulator | Assess a WebAssembly core with browser presentation versus other approaches. Prototype audio scheduling, rendering, serial/input, file/SD persistence, deployment and deterministic headless tests before choosing a framework. A web frontend is not a reason to rewrite the device models twice. |
| Scripts/build/test tooling | Assess PowerShell, C# or other tools against installation burden, portability, reproducibility and existing helpers. Consolidate repeated recipes before adding another build system. |

For each promising option, identify the concrete problem, smallest prototype,
baseline comparison and acceptance criteria. Measure performance/memory where
relevant; review dependencies/licenses, contributor setup, debugging, CI and
migration/rollback costs. Separate technical evidence from language preference.
Memory safety is one criterion, not proof of emulator accuracy or correct I/O.
Any adoption proposal needs primary-source tool/runtime documentation and a
reviewable decision record; this planning document makes no migration choice.

Keep host models independent where they serve as correctness oracles for guest
drivers. Share specifications, fixtures or generated constants when useful;
sharing the exact buggy algorithm with its validator can hide a defect.

The permanent contributor rule is in [DEVELOPMENT](DEVELOPMENT.md), with an
explicit reminder in [CODEX_NOTES](CODEX_NOTES.md). The human entry point is
[CONTRIBUTOR_GUIDE](CONTRIBUTOR_GUIDE.md).
