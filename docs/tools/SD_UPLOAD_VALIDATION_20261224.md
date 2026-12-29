# Serial SD upload validation, 2026-12-24

The selected PC-to-SD milestone is implemented for both current CPUs. It is a
normal `UTILS/SDRECV.COM` plus the PC script and shared C# framing helper. It
supports 0..65535-byte files, explicit replacement, per-frame/whole-file CRC,
receiver-driven requests, bounded retry/idle waits and prepublication cancellation.
[Usage/protocol](SD_UPLOAD.md), [deployment identities](SD_UPLOAD_FILES_20261224.csv).

## Software evidence

- Targeted builds of both receivers and HELP pass. Existing VERADUMP is rebuilt
  on both CPUs and remains byte-identical; the new nonblocking UART helper is
  selected only by SDRECV. The optional create-only stream writer likewise adds
  no instructions to existing consumers without `FAT_FILE_STREAM_NEW`.
- Memory gates pass. Receiver image/BSS are 17727/876 bytes on 6502 and
  15369/880 on Z80. Remaining state-window space is 1877/1168 bytes, respectively,
  within unchanged transient/stack regions. No resident code, syscall ABI or
  bank allocation is added.
- The original 40 real-COM guest scenarios pass, 20 per CPU, through UART/VERA/FAT. They
  include 65535-byte transfers, empty/sector boundaries, create/replace/refusal,
  bad frame/START/whole-file/commit CRC, wrong/duplicate data offsets, cancellation
  at data/commit, result replay, host disconnect, nested paths, protected files
  and disk failure. Independent host FAT reads verify file bytes, mirror
  consistency and prepublication cleanup where media remains writable. All
  cases restore UART settings and a functioning shell. Base fixture images
  remain unchanged; writes belong to private emulator overlays.
- PC client fixtures pass boundary sizes 0/1/255/256/257/511/512/513/65535,
  corrupted/lost responses, invalid success/ranges, cancellation, uncertain
  disk completion and local path/size rejection before opening the serial port.
- All 32 emulator host tests and the final complete root suite pass. Individual
  source changes used targeted checks; the full root lane ran once at completion.

Both CPU guest groups ran concurrently with isolated executables/images. Native
compiler/model writers remain serialized. An early Z80 handshake failure was
fixed by an explicit byte-width CRC comparison and revalidated with the actual
current binary; stale diagnostic fixture copies are not counted as passing.

At the initial serial-upload freeze, both new ROMs differ from their preceding capacity images only in the 2048-byte
sourced font region (1310 differing bytes each); ROM instructions/addresses are
unchanged. Across the existing 128-image inventory, only two font ROMs and two
HELP images change; 124 existing images stay byte-identical. SDRECV adds two
images. The [provenance closure](../audit/PROVENANCE_CLOSURE_20261224.md) retains
source/notice identities; no permission for removed historical versions is inferred.

Logs/receipts: `output/logs/serial-upload-20261224/`, including guest logs,
`final-host.log`, `final-root.log`, memory/size reports and `acceptance.json`.
That initial artifact freeze covers 28 images and 26 matching SD copies; the
physical follow-up below supersedes it with 30 images and 28 SD copies.

## Cancellation/result follow-up

Final protocol review found that ABORT during the result phase could release
the app before the PC's closing frame. The preceding receiver reproduces this:
it returns to the shell without replaying DONE after late ABORT. Both receivers
now hold/replay the result until a valid CLOSE or bounded idle expiry. Already
published files remain saved; cancellation cannot roll them back.

The follow-up runs the four affected cases on each CPU: data abort, commit abort,
lost DONE/replayed commit, and cancellation after DONE. All eight targeted runs
pass. The new late-cancel case also passes separately on both CPUs with a longer
observation interval, checking no premature prompt, no repeated write and a clean
shell afterward. The preceding full 40-case transfer run and 11-group root suite
remain recorded above; unchanged data/model paths are not rerun for this isolated
terminal-state correction. PC fixtures and new image/memory gates pass again.
The PC companion also accepts an already cached shared framing assembly; the
actual script is tested after preloading it, stopping at an intentionally invalid
port without any board I/O. The affected complete `test_tools` group passes
again, including this case. Other root-suite groups exercise unchanged code.
Final file identities supersede the first receiver build in the deployment CSV.

## Physical handoff

The subsequent [physical follow-up](SD_UPLOAD_PHYSICAL_20261224.md) supersedes
the initial pending state. It records a reproduced and
corrected Z80 multi-sector-cluster writer defect, updated files installed over
serial on both boards, 42 passing guest scenarios with physical-card cluster
geometry, both-board upload/editor acceptance and an initial Z80 SD I/O error
that did not recur in three maximum-file retries. A later console stall during
command entry keeps the Z80 stability follow-up open. Its cause remains unknown.
The deployment CSV now includes both corrected FWRITE overlays.

Both ordinary `output/sd/<cpu>` folders are staged, preserving user content.
The combined local bundle is `output/tools/sd-upload-20261224.zip`; each card
folder contains the 11 preceding capacity changes plus HELP, SDRECV and FWRITE, along
with PC companion files, checksums and retained notices. Keep each CPU's
EDIT/VI/ELIB package together. All 28 on-card deployment CRCs match, and both
boards pass the 21-check upload sequence, scoped utility checks and VI/EDIT
two-buffer load/save/switch checks. Those accepted runs remove their scratch
files and restore their root prompts. A later Z80 stall requires reset; the old
diagnostic directories are then removed. Continuous 128-command checks pass,
but the following serial connection is unresponsive again. Stability remains
open in the physical record. Corrected files were installed over serial; another
card update is not required.

Existing mouse/wheel interaction acceptance stays closed. Physical file CRCs
are retained in the [observed table](SD_UPLOAD_PHYSICAL_FILES_20261224.csv).

The CPU ROM programmer files are separate and not installed by SD copying or
this uploader. The owner subsequently confirmed the [new CPU ROMs and font](../WORK_STATUS.md#physical-rom-and-basic-confirmation)
on both boards. The serial checks above used the earlier ROMs.
No VERA firmware or jumper operation is part of this handoff.

## Final root-suite status

The single final `make test` lane passes all 11 groups: input, media, BASIC,
control, FAT, PSG, tools (including the PC upload client), BRICKRUN, RAYCAST,
MODPLAY and game settings. `final-root.pass` records exit status zero. No full
suite is restarted for subsequent documentation/comment or package-list changes.
Following the writer correction, the final full root lane also passes all 11
groups under `output/logs/sd-upload-physical-20261224/`. The added PC failure
diagnostic passes its affected client fixtures separately. The prior 32 host
results apply to the unchanged emulator core. The final receipt records the
physical SD checks, 42 four-sector upload guests, two four-sector editor guests,
30 deployment-source hashes and 28 staged copies. The [two-board ROM follow-up](../WORK_STATUS.md#physical-rom-and-basic-confirmation) is complete.
