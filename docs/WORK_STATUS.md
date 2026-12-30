# Work status

Updated 2026-12-29. This is the **current implementation and acceptance record**.
Priorities live only in [NEXT_WORK](NEXT_WORK.md); architectural direction is in
[ROADMAP](ROADMAP.md). Detailed measurements/hashes belong to their bounded
reports, and [COMPLETED](COMPLETED.md) is an index. Earlier chronological status
records are [archived](completed/planning/README.md), including superseded failures
and pending checks; they are not cumulative test requests.

## Current work and remaining checks

### Physical ROM and BASIC confirmation

The owner confirmed that both the 6502 and Z80 boards boot with the updated
ROMs and that the new [console font](../assets/fonts/README.md) is easier to read.
The hashes below identify the 32 KiB build images from `0199d62`.

| CPU | ROM image | SHA-256 |
| --- | --- | --- |
| 6502 | `output/rom/6502/rom_burn.bin` | `399A552F1340495FBBE4A0ED2E5563DEDB4B1BA8FFBF2C7285A211DB0109F5AE` |
| Z80 | `output/rom/z80/rom_burn.bin` | `C923A8D06F4C85160B45322C267E73C809280C3FFC8452BF155615F4BDE8DE93` |

The owner also confirmed that BASIC works on both systems. The earlier
[serial tests](basic/BASIC_NEXT_WORK.md#board-checks-private-format-28)
covered arithmetic, devices, nested arrays, error recovery and file read/write.
The first 6502 file-read run restarted once. Two repeats passed, and the cause
is still unknown. These tests used the cards before the program folders moved.

The staged [program library](../assets/basic/README.md) now separates
11 language examples, 10 board demos and 17 checks with six support files.
On 2026-12-29 both boards passed the [format 29 serial checks](basic/BASIC_NEXT_WORK.md#physical-acceptance-for-format-29).
The updated paths worked under `LEARN`, `DEMOS` and `TESTS`. All twelve
runtime files and the five checked assets on each card matched their
corresponding SD tree by CRC32. The earlier 6502 file-read restart did
not recur during this run.

Repository scripts now use `build`, `test`, `validation`, `performance`,
`utils` and `common` folders. All 126 formerly flat files have moved; Make,
CI, editor tasks, imports, current documentation and portable bundles use
their new paths. [Script guide](../scripts/README.md) and
[migration/validation record](tools/SCRIPT_LAYOUT_20261224.md).
Both complete native builds pass and all 173 frozen native images remain
byte-identical. All eleven final root-suite groups, 29 configured static
emulator host tests and extracted-package checks pass. No card update is
required. The owner resumed the Z80 console stability investigation in a
[UART/input isolation follow-up](hardware/Z80_CONSOLE_STABILITY_20261224.md).
Direct UART and resident-input probes both pass matched 90-second open/closed
port idle comparisons, return to the shell and retain identical same-boot
RAM/code/vector CRCs. The ordinary shell also passes one 90-second open and
two 90-second closed/reopen intervals. The port is closed with the board at
its root prompt and temporary files removed. These results do not establish
a cause. The owner subsequently reports everything working after the requested
keyboard-only check and directs that this issue be considered solved. It is
resolved for now by owner acceptance, with cause unknown and no production fix
claimed. Reopen only on recurrence; no further board test or update is pending
for this issue.

Application sources now mirror their staged categories: `os`, `utils`, `games`
and `diag`, with app-linked shared code in `common`. VERADUMP, VERACOMP, VERAFX,
BENCH and SIEVE ship in DIAG on both CPUs. Shell lookup is current directory,
OS, DIAG, then UTILS. [Layout and physical-card migration](../src/apps/README.md).
Both complete app builds pass. Layout-only comparisons cover 60 COM/OVL artifacts per CPU:
only HELP changes in that batch, to describe DIAG lookup. ROM and stage0 remain byte-identical;
SYSTEM grows 79 bytes on 6502 and 67 bytes on Z80. Managed staging preserves
unrelated card files and removes only obsolete aliases of the staged app.
Targeted staging and diagnostic guest/capture checks cover this migration.
At the shell prompt, type a prefix and press Up/Down to search the four saved
lines. Down past the newest match restores the draft and cursor. With an empty
prefix, Up starts with the newest command. Tab at the end of a word extends
its common prefix, ignoring ASCII case. Try `sta<Tab>` or `TYPE A:/OS/HE<Tab>`.
Unique directories get a slash. Bare commands include built-ins and COM names
from the current directory, OS, DIAG and UTILS. Tab loads `A:/OS/TAB.COM` on
demand and replaces the cached program. Missing helpers leave the draft intact.
Deploy SYSTEM.BIN, OS/HELP.COM and OS/TAB.COM together.

On 2026-12-28 both boards passed 21 paced UART shell checks each. These
included preservation of the previous command's exit status, nested and relative completion, common prefixes,
unsupported drives, wildcards, cursor-in-line insertion, prefix search across
a nonmatch and draft/cursor restoration. Send arrow escape sequences as a unit
and wait for completion before sending more characters. One unpaced 6502 burst
needed another Enter. The first 6502 CRC32 SYSTEM.BIN attempt returned the
boot banner instead of a checksum. Two retries matched staging, including one
after Tab. Cause unknown. All six staged system, shell and game CRCs matched
on each card. [Game controls and physical scope](games/RAYCAST_CAMPAIGN.md).

The filesystem/shell batch now provides sector-boundary COPY/MOVE cancellation,
replacement without deleting the existing destination first, directory-slot
self-copy rejection and an optional shared write-at service. Existing write and
append services retain their contracts. [API, cleanup and limits](sdk/FILE_WRITE.md).
Twenty new disk-backed cases and COPY/MOVE frontend checks pass on both compilers;
nine relevant existing FAT cases also pass. Linked utility and nested mutation
round trips pass on both emulated CPUs, including `/Y` and self-copy protection.
COPY/MOVE/ECHO sizes are 19113/19150/18589 bytes on 6502 and
16514/16556/16224 on Z80. The tightest 6502 stack reservation is MOVE's 697 bytes
(185 above the required minimum); both platforms pass memory gates. New range
code is optional and is not linked into these commands. Physical COPY/MOVE
overwrite, self-copy refusal, append and prepublication cancellation checks now
pass on both boards, with source/destination CRC verification.

The selected provenance follow-up has completed available-source and offline
integrity checks. Its former current-source exceptions are now closed through authorized licensed
replacements/retirement and explicit reference sourcing; [closure evidence](audit/PROVENANCE_CLOSURE_20261224.md)
preserves historical limitations. No upstream contacts were made.

The format-16 editor package is implemented and targeted checks pass on both
CPUs. EDIT has an 80-by-25 DOS-style frame, centered filename, one cyan footer,
larger gray Open/Save dialogs, wheel navigation, drag selection and clickable
buttons. VI retains its plain keyboard-driven text editor; GUI browsing and
wheel navigation are excluded. EDIALOG/EPROMPT share the bounded auxiliary
window with FPICK, and reuse the existing directory model and UI renderer.
[Package, memory budgets and timing](apps/EDIT.md); [VI controls](apps/VI.md).

Both portable compiler model/lifecycle checks, all affected guest editor
workflows, directory/filter navigation, missing/corrupt-dialog fallback and
shared browser/MODPLAY integration pass. Complete memory/overlay validation
passes. Both staged SD folders and emulator images contain the
matching package. The [44-file deployment manifest](apps/APP_WORK_FILES.csv)
records CRC32/SHA-256 identities; it does not replace physical file checks.

The preceding `b4ec2bc` final sequence passes: the root suite, all 36 editor guest workflows,
six shared-browser integrations, both compiler model/surface fixtures and all
32 host checks. Independent CPU guests run in isolation; compiler/tool fixtures
stay serialized. The emulator rebuild ran after guest readers/linkers, and
production/core hashes stayed stable across the resumed groups.
[Exact coverage, interruption recovery and evidence](completed/apps/APP_WORK_VALIDATION_20261224.md).

Physical follow-up for the preceding `3238b51` package on 2026-12-24 verifies all
44 deployed file CRCs on COM3/6502
and COM4/Z80. Filesystem checks, VI two-buffer saves and EDIT's keyboard-driven
Save-as/Open/Find/discard dialogs pass on both boards; all disposable files were
removed and root prompts restored. The user accepts EDIT/VI appearance on both
VERA displays and confirms physical wheel/drag/dialog-button controls on both.
[Physical observations](completed/apps/APP_WORK_PHYSICAL_20261224.md) and
[scoped handoff](completed/apps/APP_WORK_ACCEPTANCE_20261224.md). No new ROM, font/palette asset or
adapter firmware is required.

The user's follow-up led to faster Open-dialog/file-list redraws and a
persistent system-wide wheel-direction preference. The clipped renderer and
separate frame/list/path/hint invalidation pass focused checks on both CPUs:
opening emits 1,982 rather than 10,740 serial bytes; paging emits 384 rather than
11,059. [Measured scope and bounds](completed/apps/EDIT_DIALOG_PERF_20261224.md). The persistent
[global wheel preference](sdk/INPUT_PREFERENCES.md) passes both compiler fixtures
and both real guest integrations: boot configuration, ECHO changes, media
refresh, invalid-file/deletion fallback and document/dialog/shared-picker use.
Both system memory checks and the combined final suite pass. The SD folders
and emulator images are updated; all 44 staged files match raw artifacts.
That `b4ec2bc` update changed ten files from prior physical acceptance. Both
cards were updated and all ten CRCs match the values retained in the physical
observations. Serial observers confirm clipped selection/page
updates, and the user accepts speed, inversion and reboot persistence on both
boards. [Physical follow-up](completed/apps/APP_WORK_FOLLOWUP_PHYSICAL_20261224.md).

That run exposed an existing shared VI/EDIT filename bug outside the root
directory. Canonical names were passed back through current-directory resolution,
allowing wrong-file loads or failed saves. Both emulators reproduced it. The
[correction](completed/apps/EDITOR_CWD_PATHS_20261224.md), code `3957384`, passes all 38 editor and
six browser workflows, both compiler model/lifecycle suites and memory
validation. The unaffected full root and 32-host results are retained. Both SD
folders and emulator images are staged; all 44 staged/raw hashes match. Only
VI.COM, EDIT.COM and ELIB.OVL per CPU differ from the just-verified package,
listed in the [six-file update manifest](apps/APP_WORK_UPDATE.csv). Both cards
are updated: all six CRCs and nonroot EDIT/VI load/save checks pass. Original
files and wheel settings are preserved; scratch files are removed and both
boards are at root prompts with serial ports released. The selected application
sequence is complete. The user now selects capacity/duplication recovery (9),
then provenance (2), then licensing/headers (1); serial upload (8) is now selected
afterward. Hardware work stays deferred, with new CPU preparation expected soon.
The current capacity code/duplication pass is committed and both full native
builds/memory gates pass. The [capacity record](performance/CAPACITY_RECOVERY_20261224.md)
owns the 128-image before/after inventory, 24 changed image identities, verified
22-file SD handoff and two separate ROM images. Full final software acceptance
passes, including the root suite, additional models/tools, 56 system/editor/
browser workflows, CRC32 groups, 32 host checks and frozen artifact identities.
The subsequent [physical SD follow-up](tools/SD_UPLOAD_PHYSICAL_20261224.md)
passes on both boards: all changed card CRCs, scoped utilities and two-buffer
VI/EDIT saves. The owner subsequently confirmed the CPU ROMs and console font on both boards.
The [provenance handoff](audit/PROVENANCE_PENDING.md)
now records licensed replacement fonts, retirement of the unused LCD experiment
and explicit SD reference sourcing, closing the five current-source exceptions. The owner-approved [GPLv3-only policy](audit/LICENSING_PROPOSAL_20261224.md)
is applied through root LICENSE/COPYRIGHT and retained subfolder notices;
no bulk headers were inserted. Some constrained regions retain small margins, so new features
still need measured size/stack gates.
Renderer, wheel and filename acceptance remain closed.

The selected serial-upload milestone is implemented as normal UTILS/SDRECV.COM
on both CPUs and scripts/utils/sd_upload.ps1. It supports 0..65535-byte binary files,
CRC/retry, explicit replacement and cancellation before FAT publication. Forty
real-COM integration cases, PC fixtures, all 32 host tests and the full final
root suite pass. The [physical follow-up](tools/SD_UPLOAD_PHYSICAL_20261224.md)
verifies the copied files and records a corrected Z80 multi-sector-cluster
writer defect. Both boards already have the corrected SDRECV, ECHO and FWRITE
files, installed and CRC-checked over serial. Forty-two upload guest scenarios
and both editor save workflows pass with the cards' four-sector geometry.
Both boards complete the full physical upload sequence, including maximum
size and cancellation, and scoped two-buffer VI/EDIT checks. All 28 final card
CRCs match. An initial Z80 SD I/O error did not recur after power cycling in
three full-size retries, including the complete cancellation sequence; its cause
remains unknown and is retained in the record. After the final CRC checks, the
Z80 stalls again during cleanup command entry, before any deletion. Its console
stability follow-up was opened. The owner confirms the local keyboard is frozen too.
After reset, old diagnostic directories are removed and both a 128-command
physical session and an emulator continuous-session prefix pass. The next serial
connection again gets no response before any file operation. TX/RX/ground-only
wiring is confirmed. A persistent connection passes four SYSTEM RAM CRCs through
VI/EDIT saves, then short reopen/idle checks pass; a 90-second closed-idle check
stalls mid-STATUS. OS vectors and the call gate match independent linked-map
references before failure. No frozen-state snapshot is available; the normally
working physical reset button needs power cycling in this condition. The
stability issue and one vector-test scratch folder were pending at that point.
The later UART/input/shell idle comparisons pass and remove the scratch files;
the owner then reports the keyboard-only check working and accepts closure for
now. The cause remains unknown; this is not an identified software fix.
The [PC companion now verifies stored-file CRC automatically](tools/SD_UPLOAD_PC_READBACK_20261224.md)
before reporting success and waits for shell recovery before closing. Affected
PC fixtures and both-board create/replace/empty/refusal checks pass, plus 6502
cancel, maximum-size readback and explicit verifier bootstrap. No new native
image or card update is required. No unproven native stability fix is applied.
Both SD folders and
the combined update bundle are staged. Both CPU ROMs were updated separately. The uploader writes SD files only.

The requested Actions run failed in Windows packaging after the provenance
change: five valid license/font files were absent from the exact package
allowlist. The list and notice checks are corrected, with the strict payload
count retained. Static-runtime tests and extracted-package/CLI checks pass
locally; [reproduction and scope](audit/CI_PACKAGE_FAILURE_20261224.md).
A new remote Actions result is pending the fix reaching GitHub.

The emulator phase is **done for now**, accepted by user direction on
2026-12-23 for current 6502/Z80 development and existing VGA workloads.
The known Z80 VERA read behavior remains documented and modeled; resolving
its cause is not a completion prerequisite. Other accuracy limits are retained
as deferred work. New hardware/system/platform changes must include emulator
parity or an explicit linked follow-up. [Acceptance and evidence](../emulator/docs/WORK_STATUS.md).
The remaining non-emulator work is enumerated in [NEXT_WORK](NEXT_WORK.md#remaining-work-items).

[BOS BREACH / RAYCAST](games/RAYCAST.md) is an original first-person arena
prototype, built/staged and emulator-validated on both CPUs, 2026-12-07.
Textured walls, collision, five sentinels, shooting, health, minimap, exit,
pause/reset, sound, detail/speed controls and cached relaunch are implemented.
An optional [40T tile mode](games/RAYBENCH2.md#gameplay) follows 40R on V.
The original 80-ray view remains the default. The physical comparison
used RAYBNCH2. Both boards passed CRC32 and serial launch/exit checks for the
playable game. The player found 40T walls harder to read with little
perceived speed change from 40. Prefer bitmap 40 for reduced detail.
An isolated [VERA wall pattern experiment](games/RAYBENCH2.md#pattern-experiment)
restores most seams, with smaller turn gains than 40T on Z80.
Bitmap 40 and 40R now use [compiled joint masks and stronger face shading](games/RAYCAST.md#precomputed-bitmap-walls).
Both emulators passed. Physical visibility feedback on this build is pending.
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
Its physical comparison is closed by the later installed and measured batches
recorded below; no repeat of this superseded revision is pending.
The user requested a saved commit checkpoint after enumerating remaining work.
The [optimization inventory](games/RAYCAST_OPTIMIZATION.md) records known
candidates, memory limits, rejected approaches and acceptance gates. This
checkpoint adds no further game behavior beyond the validated revision-7 batch.
The user subsequently authorized work across all fourteen areas. The
[first inventory pass](games/RAYCAST_INVENTORY_PASS.md), private revision 8,
adds native sampled-row composition, smaller Z80 invalidation, reciprocal and
VERA setup changes, memory recovery and broader phase/scene measurements.
Both CPU emulator suites pass with unchanged normal viewport pixels; gains
primarily benefit 40R, with small full-mode overhead reported explicitly.
The slower isolated compiler-speed experiment is rejected. The user copied the
staged GAMES folders to both boards. COM3=6502 and COM4=Z80: revision-8 serial
lifecycle passes on both with matching COM sizes/overlay headers, two launches,
mode command delivery and Q/Ctrl-C returns. Both remain at root prompts.
The user reports both updated systems still work fine, 2026-12-09. Z80 remains
substantially slower; 40R may feel slower than 40 in a quick judgment. Basic
operation is accepted, while physical frame timings, the 40/40R ordering and
separate heard-audio acceptance remain unconfirmed. The handoff uses staged
folders, without a release/ZIP workflow.
The authorized [physical mode benchmark](games/RAYCAST_BOARD_BENCH.md) is now
complete on both boards. Fixed-sequence average render times are 89.1 / 81.3 ms
for 6502 in 40 / 40R, and 197.7 / 176.9 ms for Z80. The paced 32-command sequence
produces 32 / 32 pictures on 6502 and 16 / 18 on Z80, with zero drops and matching
final model state. Both return to root prompts. The optional RAYBENCH diagnostic
shares production code; normal revision-8 COM/OVLs remain byte-identical. These
bounded physical timings supersede the unmeasured 40/40R ordering above, while
other scenes, subjective smoothness, adapter latency and heard audio stay separate.
The next [Z80 wall/coverage/arithmetic batch](games/RAYCAST_Z80_SPANS.md) passes
focused raster/all-denominator/fused-model checks, the complete Z80 guest/fault
suite and representative scene probes. Physical COM4 comparison confirms fixed
render time improving from 197.7/176.9 ms to 182.2/165.1 ms (40/40R), with 17/19
paced pictures versus 16/18 for the same 32 commands and zero drops. The user
installed the staged Z80 folder; the board returned to root. Normal viewport
hashes match; the 6502 package and both OVLs remain byte-identical. Z80 BSS ends
at `$7D5A`, with 166 bytes of gate headroom; observed stack minimum stays `$8185`.
The subsequent [address/bookkeeping/pacing batch](games/RAYCAST_Z80_ADDRESS.md)
passes full/half native/reference register-batch probes, the Z80 guest/fault
suite and scene matrix. COM4 measurement confirms render times of 177.2/159.4 ms
in 40/40R, with 18/20 paced pictures for the same 32 commands, zero drops and
shorter completion time. The user installed the staged folder; the board returns
to root. Shared C retains register policy and hoists frame constants; the native
helper only emits eight prepared register writes. BSS ends at `$7D6A`, leaving
150 bytes below the gate; minimum SP remains `$8185`. Normal viewport hashes,
6502 binaries and both OVLs remain unchanged.
The next [exact-height and ray-math pass](games/RAYCAST_Z80_HEIGHT.md) adds exact
clamp shortcuts/memoization and faster fractional/texture multiplies on Z80.
Exhaustive height, independent fraction/product and fused model checks, the full
Z80 guest/fault suite and all scene probes pass. COM4 measurement confirms
174.5/156.9 ms fixed render time in 40/40R and 19/21 pictures for the same 32
commands, with zero drops. The finite sequence takes longer; host presentation
trace results are mixed and are not a general latency gain. The user installed
the combined folder and the board returned to root. Pixels, 6502 files and OVLs
match; BSS ends at `$7D6D` (147 bytes below gate), with minimum SP still `$8185`.
The [projection/page-fill batch](games/RAYCAST_Z80_BATCH.md) is installed and
validated on COM4: physical fixed 40/40R render time improves about 1.0%/1.2%
to 172.69/155.04 ms, with exact emulator
pixels and unchanged paced picture counts. Ratio/fill/fused fixtures, gameplay,
faults and all scenes pass. Frontend headroom/SP remain unchanged; the aligned
column costs 255 auxiliary BSS bytes, leaving 942 bytes there. All eight physical
trials pass with zero drops and the board returns to root. Selected fixed windows
agree with the 10 MHz emulator within about 0.24%; 6502 files are unchanged.
The next [traversal/seam/reciprocal batch](games/RAYCAST_Z80_CORE.md) is staged
and validated on COM4. Isolated changes all improve fixed rendering; combined
40/40R times are 164.60/147.44 ms (about 4.5%/4.8% faster), with 20/22 paced
pictures instead of 19/21 and no drops. Walking and all scenes improve; exact
pixels, model/raster/arithmetic, gameplay/fault and stack checks pass. COM grows
658 bytes and BSS two bytes; frontend headroom is 145 bytes. Modules/6502 files
are unchanged. COM4 confirms 164.86/147.58 ms fixed render time, 20/22 paced
pictures, zero drops and root return. Its finite paced windows are slightly
longer/similar; this is not an input-latency gain.
The following [actor/bounded-row batch](games/RAYCAST_Z80_ROWS.md) is installed
and validated on COM4. Actor shape tables and visibility-only reset combine with
an 80-source-row partial-transfer limit and shared raw loops. Fixed render time
improves about 0.6% in both 40/40R; open scenes improve 2..4%, near-wall scenes
are essentially unchanged. Full gameplay/faults and per-column byte/source/
register checks pass, with the same viewport hash and stack use. COM sizes are
19062/19094, leaving 138/106 bytes before their image limit; BSS headroom is
142 bytes. COM4 confirms 163.50/146.84 ms fixed rendering (about 0.8%/0.5% faster),
20/22 paced pictures, zero drops and root return.
The [code/frame-ray batch](games/RAYCAST_Z80_TIGHT.md) is installed and physically
validated: 162.49/145.24 ms fixed rendering, 20/22 paced pictures, zero drops and
root return. Its common setup, packed exact actor terms, paired camera products
and C frame-angle selection recovered 73 bytes.
The [dispatch/transfer batch](games/RAYCAST_Z80_DISPATCH.md) is installed
and physically validated: 158.76/142.34 ms fixed rendering, about 2.3%/2.0%
faster than its predecessor, 21/23 paced pictures, zero drops and root return.
The [foreground/cast setup batch](games/RAYCAST_Z80_SETUP.md) is installed
and physically validated on COM4 at 157.25/140.88 ms fixed work, 21/23 paced
pictures, zero drops and root return.
The [combined CPU pass](games/RAYCAST_PORTABLE_BATCH.md), 2026-12-10, is
installed and passes the automatic comparison on COM3/COM4. Physical fixed
40/40R means are 85.57/76.08 ms on 6502 and 148.01/131.58 ms on Z80, within
0.6% of the unchanged emulator profiles. Both boards have zero drops, matching
pose/health and root return. Paced pictures are 32/32 on 6502 and 23/25 on Z80;
the emulator's Z80 40 count is 22, so paced behavior remains a separate result.
Emulator fixed-work gains are 4.2%/6.0% on 6502 and 5.6%/6.4% on Z80; all nine
scene maxima improve on each CPU. Pixels and overlays remain identical. Portable
and native changes were trialled across CPUs, with slower/oversized experiments
rejected and coupled assembly grouped behind independent backend guards.
The 6502 leaves one byte before its 512-byte stack reserve; Z80 benchmark image
headroom is 77 bytes. Further additions require space recovery. No further SD
update or hardware repeat is pending for this selection.
The subsequent [space/render/input pass](games/RAYCAST_REFINEMENT.md) is
installed and passes the combined physical comparison on both CPUs: zero
drops, matching pose/health, root return and fixed timings within 0.5% of
the unchanged emulator.
It preserves the 10 Hz simulation and exact pixels, improves sampled rendering,
and merges late fire/use taps into the next queued step. The report records
memory margins and small actor-scene tradeoffs. Feature expansion is deferred.

The [remaining performance/memory pass](games/RAYCAST_FINISH.md) is now
physically validated on both CPUs, with zero drops and root return.
6502 fixed 40/40R work improves 11.0%/12.0%; Z80 gains are smaller and its
paced 40R sample completes one more picture. Engine headroom grows by
286/198 bytes. Exact pixels, bounded mixed input and staged module-failure
checks pass. Physical fixed timings agree with the emulator within 0.23%.

The following [three-zone campaign/control update](games/RAYCAST_CAMPAIGN.md)
is staged for both CPUs. It adds two map variations, retry/advance/final-wrap
behavior, zone messages, revised help and SNES X door use. Both compiler models
and actual guest campaign flows pass, with unchanged rendering cost. Private
revision 9 required installing all three matching game files. The user reports
both updated boards running. Both pass staged-size/overlay-header checks and
two physical serial launch/help/retry/exit cycles, ending at root prompts.
A full hardware campaign playthrough is outside the serial check; the earlier
performance selection's physical validation remains complete.

Revision 10 adds Start Game, Help and Quit, moves instructions into the field
manual and accepts a fresh SNES X at all results. The owner confirmed X and
reviewed the new menu and Help. Both boards passed repeated launch, serial
navigation, menu Quit, Q and Ctrl-C cleanup. The owner reported a successful controller-only
playthrough on 2026-12-28, closing campaign acceptance.

Visual frame rate and difficulty
remain limited; this is a bounded original three-zone raycaster, not a Doom port.

BRICKRUN release readiness closed on 2026-12-28 with owner confirmation of
appearance and operation on both physical boards. All 52 probes per CPU match
baseline model and bitmap hashes. Peak sampled play work at simulated 10 MHz
is 36.42 ms on 6502 and 49.92 ms on Z80. Automated checks cover all five layouts,
victory, game over and restart. [Release evidence](games/BRICKRUN_RELEASE.md).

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

The 2026-12-11 [provenance/maintenance follow-up](completed/audit/PROVENANCE_REVIEW.md)
records fresh upstream comparisons, local import-history boundaries, offline
integrity checks and corrected stale status statements. Missing source/permission
facts remain explicit; no guest behavior, deployment or hardware retest changes.

| Area | Current boundary and evidence |
| --- | --- |
| ROM / OS / FAT / banking | Both boards boot accepted ROM/stage/system packages. Final audit batch `807f773` passed its scoped boot/file/bank/conditional-RTC/cached-game checks by user report, 2026-12-06. [Closeout](audit/CODE_AUDIT_FINAL.md). Existing mutation commands and file-boundary cancellation are delivered; FAT is not journaled. |
| BASIC | Format 29 with shared writer 12 passed on both physical boards. [Serial verification](basic/BASIC_NEXT_WORK.md#physical-acceptance-for-format-29), [reference](basic/BASIC_REFERENCE.md), [program library](../assets/basic/README.md). |
| Latest BASIC performance | `a358a8d` atom guard and `f3c139d` CRC/engine-prefix batch are hardware-accepted on both systems, 2026-12-06. CACHECHK closes the latter; no repeat is pending. [Measured costs/results](basic/completed/TRANSFER_BATCH.md). Optimization remains ongoing, not a general speed guarantee. |
| VI | Initial editor/save/run workflow and typing improvement accepted by user report; original physical CPU coverage was not specified. Recent shared-loader CRC change passes VI guest checks on both CPUs and belongs to the accepted transfer batch. [Guide](apps/VI.md). Search, bounded undo/counts/registers, save-as and two buffers are accepted by user report. DOS-style EDIT presentation, basic mouse interaction and shared VI relocation/file transitions are also accepted by user report, 2026-12-06; [scoped evidence](completed/apps/EDITOR_GUI.md). |
| Input adapter | Main ATtiny firmware supports keyboard, mouse/buttons/wheel and SNES; combined loss/framing/modifier/reset recovery passed the supplied checks on both systems, 2026-12-05. [Accepted recovery](completed/audit/ATTINY_INPUT_RECOVERY.md). No reflash pending. |
| RTC / I2C | RTC functionality recovered after corrected SDA wiring. The owner moved the RTC and amplifier breadboard to the 6502 and confirmed both worked on 2026-12-28, closing #13. The new PCBs are in fabrication. Keep DATE checks conditional on RTC presence. Shared I2C stretch handling is covered by compiler and scoped audit evidence. |
| PSG / amplifier | LM324 stereo and BASIC normal/error/Ctrl-C mute/recovery accepted on both boards; shared timed effects and native consumers accepted, 2026-12-03. [Audio guide](audio/VERA_AUDIO_QUICKSTART.md), [effects](completed/PSG_EFFECTS.md). |
| BRICKRUN / settings | Native playable game, controls/mouse fixes, audio and saved shared controls accepted on both boards. Generic schemas/options, stable-ID saves, migration and the corrected utility install are accepted on both systems, 2026-12-06; [evidence](completed/games/GAME_SETTINGS_SCHEMA.md). [Game](games/BRICKRUN.md), [settings](games/GAME_SETTINGS.md). [Release accepted on both boards](games/BRICKRUN_RELEASE.md), 2026-12-28. |
| MODPLAY | Sampled stereo playback accepted at 19836/9155 Hz (6502/Z80); bounded effects/live panel, cached launch and resource EOF fixes are delivered. [Current contract](audio/MODPLAY.md). Pause/resume, prepared-song restart, volume, cached defaults and stop passed on both physical boards, 2026-12-06; [controls evidence](completed/audio/MODPLAY_CONTROLS.md). The next proposed review targets sustainable PCM rate, sample quality and memory use on both CPUs. |
| BENCH | Checked 32-bit totals and block-range preflight pass compiler/native checks on both CPUs; committed as `f1e1ee9`. [Contract](performance/BENCH.md). No manual test required. |
| SIEVE | Standard-C and native kernels, scoped compiler profiles and one-command comparison accepted on both 10-MHz boards; emulator frame counts match. [Evidence](performance/SIEVE.md). Not full CPU conformance. |
| Code audit / provenance | Repository-wide review and software/hardware follow-ups are complete with explicit review levels. Known missing origin/license facts remain in [THIRD_PARTY](../THIRD_PARTY.md). [Coverage and limits](audit/CODE_AUDIT.md). Reuse/readability review is now a standing rule, not an open full-audit milestone. |
| Emulator / output tooling | Done for now by user acceptance, 2026-12-23, for existing 6502/Z80 VGA workloads. Includes persistence/debug/replay, optional ATtiny firmware, clocked rev4/R48 graphics/audio/FX, installed-board compatibility and extracted Windows delivery. MSVC 29/29 and GCC/Clang 31/31 final suites pass. Known Z80 VERA read limitations and deferred video/electrical/analog boundaries remain explicit, not completion blockers. New hardware/system/platform work includes emulator parity or a linked follow-up. [Acceptance/evidence](../emulator/docs/WORK_STATUS.md), [accuracy](../emulator/docs/ACCURACY.md), [output layout](BUILD_OUTPUT.md). |

## Acceptance policy

A source scan, build, size gate, emulator run and user hardware report are different
evidence. State the affected revision/artifacts and scope; do not turn a bounded
pass into a broader hardware claim. Accepted investigations and manifests are
archived together. Keep only currently pending checks here, and never carry old
manual suites into unrelated changes. Human contributors start at the
[contributor guide](CONTRIBUTOR_GUIDE.md), not chat history.
