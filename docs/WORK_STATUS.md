# Work status

Updated 2026-12-08. This is the **current implementation and acceptance record**.
Priorities live only in [NEXT_WORK](NEXT_WORK.md); architectural direction is in
[ROADMAP](ROADMAP.md). Detailed measurements/hashes belong to their bounded
reports, and [COMPLETED](COMPLETED.md) is an index. Earlier chronological status
records are [archived](completed/planning/README.md), including superseded failures
and pending checks; they are not cumulative test requests.

## Current work and remaining checks

[BOS BREACH / RAYCAST](games/RAYCAST.md) is an original first-person arena
prototype, built/staged and emulator-validated on both CPUs, 2026-12-07.
Textured walls, collision, five sentinels, shooting, health, minimap, exit,
pause/reset, sound, detail/speed controls and cached relaunch are implemented.
Both-compiler models and actual guest lifecycle/combat/stream/stack checks pass.
The user reports the initial prototype functioning well enough in the emulator
and on both physical systems, 2026-12-08, with distracting foreground redraw.
The follow-up composes foregrounds into each column before its VRAM write and
caches projected actor geometry; both-CPU transient-pixel/dirty-write checks and
the existing lifecycle suite pass. Initial completed images match the baseline.
The user reports that redraw looks better. The combined follow-up now includes
a keycard/security-door/medkit route, title/help, clocked controls and strafing,
distinct attacked feedback and measured native helpers. The complete model,
both-emulator lifecycle/control/audio/stack and module-fault batch passes.
Native selection follows actual game measurements: both CPUs use VERA helpers;
65C02 additionally uses grid-walk/reciprocal leaves. The later native batch below
replaces the Z80 cast path after its fused implementation demonstrates a gain.
The user reports that native-helper build looks better. The selected next batch
improves column composition, doubles angle resolution with independent turn
sensitivity, and adds brief hit reactions, four-way damage indicators and an
impact transient. Both CPU suites pass, including visible feedback/setting
checks, sustained controls, cleanup, stack and module failures.
The user reports that it looks nice and runs better on 65C02. A subsequent
equivalent-output pass caches repeated ray setup, tightens 65C02 transfers and
adds a measured Z80 column leaf. Both full suites pass; a compiler-speed
experiment that lost held input was rejected.
The user still reports Z80 slow and selected all four native follow-ups. Native
foreground/projection on both CPUs, fused Z80 casting and four-byte 65C02 VERA
copies reduce the controlled emulated update to 158.6 / 254.3 ms (65C02/Z80).
[Preceding measurements and artifacts](games/RAYCAST_KERNELS.md). The user reports
hardware improvement on Z80 and almost playable performance on 65C02; numerical
physical timings remain unmeasured. The next selected combined batch adds fused
65C02 casts, angle-only reuse, paired VERA stripes and unrolled wall fills, reducing
controlled straight updates to 107.4 / 217.0 ms (65C02/Z80). Fresh-angle samples
are reported separately. [Paired batch](games/RAYCAST_PAIRED.md).
The user reports it looking good and selected faster turning, center-first
drawing and optional reduced vertical detail. These pass both emulator suites:
normal 80-ray updates are 99.2 / 212.1 ms, fresh-angle updates 114.7 / 244.6 ms,
and responsive 40R updates 79.0 / 167.8 ms (65C02/Z80). The center completes
earlier without changing finished normal-mode pixels. All three modes retain
bounded input/release and cleanup. [Current batch and handoff](games/RAYCAST_RESPONSIVE.md).
Its short physical comparison remains pending.
The user requested a saved commit checkpoint after enumerating remaining work.
The [optimization inventory](games/RAYCAST_OPTIMIZATION.md) records known
candidates, memory limits, rejected approaches and acceptance gates. This
checkpoint adds no further game behavior beyond the validated revision-7 batch.
Visual frame rate and difficulty
remain limited; this is a bounded original level, not a Doom port or campaign.

BRICKRUN's bounded pacing/rendering pass is emulator-validated on both CPUs,
2026-12-07: 52 phase probes each, baseline state/pixel equivalence, overload
recovery, controls/lifecycle, sustained input and memory gates pass. No new
hardware check is requested for this equivalent-output batch. Heavy sampled work
still reaches 42/58 ms at 10 MHz; this does not close strict wall-clock pacing or
subjective difficulty/release acceptance. [Costs, policy and hashes](completed/games/BRICKRUN_PACING.md).

The shared file picker for EDIT, VI and MODPLAY, including the file-open redraw
follow-up, is accepted by user report, 2026-12-06. Compiler/native, gain-table
byte-oracle and memory checks cover both CPUs; the final hardware confirmation
did not separately enumerate CPU-specific steps. No checks remain pending for
this batch. [Archived acceptance, costs and hashes](completed/sdk/FILE_PICKER.md);
[current API/install guide](sdk/FILE_PICKER.md). Tera Term zero character delay
fixes picker arrows; the OS input timeout remains unchanged.

The DOS-style EDIT/mouse and shared VI relocation/file-transition handoff is
accepted by user report, 2026-12-06. [Archived scope and evidence](completed/apps/EDITOR_GUI.md).
No hardware checks remain pending for this editor batch. Optional extensions
remain in [NEXT_WORK](NEXT_WORK.md); accepted suites need no repeat.

Shared serial Escape is accepted on both physical boards by user report,
2026-12-06: Escape alone leaves VI insert mode and cancels EDIT dialogs; arrows,
typing and shell recovery pass the supplied checks. Focused compiler/routing,
5/10/20 MHz native guest and memory checks also pass. No hardware checks remain
pending. [Archived scope, costs and deployment hashes](completed/sdk/SERIAL_ESCAPE.md);
[current decoder contract](sdk/SERIAL_INPUT.md).

## Accepted baseline

| Area | Current boundary and evidence |
| --- | --- |
| ROM / OS / FAT / banking | Both boards boot accepted ROM/stage/system packages. Final audit batch `807f773` passed its scoped boot/file/bank/conditional-RTC/cached-game checks by user report, 2026-12-06. [Closeout](audit/CODE_AUDIT_FINAL.md). Existing mutation commands and file-boundary cancellation are delivered; FAT is not journaled. |
| BASIC | Selected portable integer language is accepted on both boards: math/random, strings and one-dimensional arrays, IF, read channels, graphics text/scrolling, sprites and PSG bindings. Private format **17**, shared writer 12; deploy all nine matching files. [Reference](basic/BASIC_REFERENCE.md), [release scope](basic/completed/BASIC_RELEASE_CHECKLIST.md). |
| Latest BASIC performance | `a358a8d` atom guard and `f3c139d` CRC/engine-prefix batch are hardware-accepted on both systems, 2026-12-06. CACHECHK closes the latter; no repeat is pending. [Measured costs/results](basic/completed/TRANSFER_BATCH.md). Optimization remains ongoing, not a general speed guarantee. |
| VI | Initial editor/save/run workflow and typing improvement accepted by user report; original physical CPU coverage was not specified. Recent shared-loader CRC change passes VI guest checks on both CPUs and belongs to the accepted transfer batch. [Guide](apps/VI.md). Search, bounded undo/counts/registers, save-as and two buffers are accepted by user report. DOS-style EDIT presentation, basic mouse interaction and shared VI relocation/file transitions are also accepted by user report, 2026-12-06; [scoped evidence](completed/apps/EDITOR_GUI.md). |
| Input adapter | Main ATtiny firmware supports keyboard, mouse/buttons/wheel and SNES; combined loss/framing/modifier/reset recovery passed the supplied checks on both systems, 2026-12-05. [Accepted recovery](completed/audit/ATTINY_INPUT_RECOVERY.md). No reflash pending. |
| RTC / I2C | RTC functionality recovered after corrected SDA wiring. Final audit DATE check is conditional on a connected RTC; do not claim a second physical RTC installation. Shared I2C stretch handling is covered by compiler and scoped audit evidence. |
| PSG / amplifier | LM324 stereo and BASIC normal/error/Ctrl-C mute/recovery accepted on both boards; shared timed effects and native consumers accepted, 2026-12-03. [Audio guide](audio/VERA_AUDIO_QUICKSTART.md), [effects](completed/PSG_EFFECTS.md). |
| BRICKRUN / settings | Native playable game, controls/mouse fixes, audio and saved shared controls accepted on both boards. Generic schemas/options, stable-ID saves, migration and the corrected utility install are accepted on both systems, 2026-12-06; [evidence](completed/games/GAME_SETTINGS_SCHEMA.md). [Game](games/BRICKRUN.md), [settings](games/GAME_SETTINGS.md). Release/difficulty polish is separate. |
| MODPLAY | Sampled stereo playback accepted at 19836/9155 Hz (6502/Z80); bounded effects/live panel, cached launch and resource EOF fixes are delivered. [Current contract](audio/MODPLAY.md). Pause/resume, prepared-song restart, volume, cached defaults and stop passed on both physical boards, 2026-12-06; [controls evidence](completed/audio/MODPLAY_CONTROLS.md). Oversized streaming, tracker and background game music remain future work. |
| BENCH | Checked 32-bit totals and block-range preflight pass compiler/native checks on both CPUs; committed as `f1e1ee9`. [Contract](performance/BENCH.md). No manual test required. |
| SIEVE | Standard-C and native kernels, scoped compiler profiles and one-command comparison accepted on both 10-MHz boards; emulator frame counts match. [Evidence](performance/SIEVE.md). Not full CPU conformance. |
| Code audit / provenance | Repository-wide review and software/hardware follow-ups are complete with explicit review levels. Known missing origin/license facts remain in [THIRD_PARTY](../THIRD_PARTY.md). [Coverage and limits](audit/CODE_AUDIT.md). Reuse/readability review is now a standing rule, not an open full-audit milestone. |
| Emulator / output tooling | Functional two-CPU core/frontend and automatic guest checks exist; feature work stays paused. Generated output, logs/tests/experiments and managed SD images have defined folders. [Accuracy](../emulator/docs/ACCURACY.md), [output layout](BUILD_OUTPUT.md). |

## Acceptance policy

A source scan, build, size gate, emulator run and user hardware report are different
evidence. State the affected revision/artifacts and scope; do not turn a bounded
pass into a broader hardware claim. Accepted investigations and manifests are
archived together. Keep only currently pending checks here, and never carry old
manual suites into unrelated changes. Human contributors start at the
[contributor guide](CONTRIBUTOR_GUIDE.md), not chat history.
