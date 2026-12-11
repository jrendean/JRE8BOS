# Development notes

Planning ownership: NEXT_WORK = ordered backlog, WORK_STATUS = accepted baseline/pending checks, ROADMAP = long-term direction. Link bounded evidence; do not append the same progress log to all three. Archive superseded status rather than reopening completed work.

Project conventions for all contributors now live in [DEVELOPMENT.md](DEVELOPMENT.md).

Standing provenance requirement (user direction, 2026-12-11): include author,
upstream URL/pinned revision, license/notices, local changes and affected files
whenever external code/data or behavioral references are introduced. Update
THIRD_PARTY.md and retain required notices in the same change. Do not guess
unknown rights or import history; completed research and remaining external
facts are distinguished in [the archived review](completed/audit/PROVENANCE_REVIEW.md).

Use [the documentation index](README.md) and subject folders for new documents.
Archive accepted investigations with their evidence under `completed/`; keep
unfinished work active and repair links and tool references with every move.

Follow [BUILD_OUTPUT.md](BUILD_OUTPUT.md): use `output/logs` for standalone logs,
`output/tests` for fixtures and `output/experiments/<label>` for investigation
builds, baselines and generated helpers. Keep deployment folders easy to find;
do not leave loose logs/probes at the output root.

Install tests must mirror shipping directories/search order. Do not overwrite a
stale root/OS utility in a private image and accidentally hide a UTILS upgrade.
Use shared staging helpers and document physical-card alias removal; see the
install-test rule in [DEVELOPMENT.md](DEVELOPMENT.md).

For every game, follow [GAME_DEVELOPMENT.md](games/GAME_DEVELOPMENT.md). Carry forward
the dirty rendering, bounded input/timing, mouse, audio and cleanup rules rather
than rediscovering these fixes in each game.

Before writing or changing code, search for existing implementations and reusable
OS/SDK/build/test helpers. Reuse or extend an appropriate contract; when behavior
belongs to multiple consumers, maintain one reusable implementation with thin
adapters. If sharing would change semantics or hurt a constrained target, document
why the separation is intentional. Do not add abstraction merely to remove
similar-looking lines, or share an implementation with its independent oracle.

The requested **all-code duplication/redundancy audit and fixes**, plus the
language/framework suitability review, are tracked in [CODE_AUDIT](audit/CODE_AUDIT.md).
Review guest, firmware, emulator and tooling; C#, Rust and a web emulator are
candidates to assess, not approved rewrites. Keep measured tradeoffs and decisions
in repository documents. Follow [CONTRIBUTOR_GUIDE](CONTRIBUTOR_GUIDE.md) so humans
can understand, build, validate and continue the work without Codex or chat history.

For ongoing work, apply the cleanup rules in DEVELOPMENT: attribute external
sources and preserve notices; explain high-level contracts and unusual choices;
check touched code/callers for dead, duplicated, unsafe or wasteful behavior.
Prefer existing shared implementations, but measure code/RAM/stack/timing on
each affected CPU before accepting a refactor as an optimization. Preserve
independent oracles, generated-source provenance and intentional CPU differences.
Record unresolved findings honestly and keep validation specific to the change.
Keep test execution economical: run the smallest relevant compiler/emulator
fixtures, save full logs and summarize results. Reuse valid unchanged evidence;
do not rerun long release, song or stress suites without a relevant change or
failure. Prefer `.BAS` checks and short, scoped hardware commands over manual
transcripts. Broaden only when the change or an unresolved concern warrants it.
