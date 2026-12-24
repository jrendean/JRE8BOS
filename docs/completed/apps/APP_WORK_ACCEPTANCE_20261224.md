# Application work: deployment and physical checks

This is the scoped hardware handoff for the 2026-12-23 source/DIAG,
filesystem and editor changes. Previous emulator and app acceptances remain
closed. All behavior below is now accepted; these are historical, scoped checks.

2026-12-24 result: both cards' 44 file identities and the serial filesystem/editor
workflows pass, and the user accepts EDIT/VI appearance on both VERA displays.
The user also confirms physical wheel, drag and dialog-button controls on both.
[Observations and evidence](APP_WORK_PHYSICAL_20261224.md).
The [dialog redraw](EDIT_DIALOG_PERF_20261224.md) and system-wide
wheel follow-ups are now accepted on both boards too.
[Physical observations and the separately found path bug](APP_WORK_FOLLOWUP_PHYSICAL_20261224.md).

## Filename correction handoff

The [shared nonroot path correction](EDITOR_CWD_PATHS_20261224.md), code `3957384`, passes
final software and both-board physical validation. The user copied the three
matching OS files per CPU and rebooted. All six CRCs and nonroot EDIT/VI
load/save checks pass; wheel settings and original files are preserved and all
scratch files removed. Both boards are at root prompts with ports released.
No further card, editor, mouse or redraw checks remain for this sequence.

## Redraw and wheel follow-up handoff

The final software suite passes and both SD folders/emulator images are staged.
[Validation and limits](APP_WORK_VALIDATION_20261224.md); the ten historical changed-file
CRCs are retained in [physical observations](APP_WORK_FOLLOWUP_PHYSICAL_20261224.csv).
This update's ten changed-file CRCs, clipped redraw output and user speed,
inversion and reboot-persistence checks pass on both boards. The steps below
record that accepted scope; the filename correction above is accepted too.

- Copy the matching `output/sd/6502` and `output/sd/z80` contents to their cards,
  preserving user files, then reboot with JP1 open and leave the root prompts.
  SYSTEM.BIN, HELP.COM and EDIT's matching COM/OVL/dialog modules are the changed
  package. Copy the whole matching OS folder to avoid mixing editor modules.
- Automated serial checks will verify changed file CRCs and small disposable
  editor/file workflows. Physical mouse motion itself needs the user.
- In EDIT, open the Open/Save dialog and move selection, scroll and page through
  a directory with multiple pages. Confirm the frame/buttons remain steady and
  list navigation feels faster. No new performance claim is made before this check.
- Quit EDIT, run `ECHO INVERT > A:/OS/WHEEL.CFG`, then reopen EDIT and check the
  document, Open/Save lists and Ctrl-L shared picker. All should reverse wheel
  direction. Reboot and check that the preference persists. Restore with
  `ECHO NORMAL > A:/OS/WHEEL.CFG` if desired. [Preference details](../../sdk/INPUT_PREFERENCES.md).

No ROM, font, VERA flash or input-adapter firmware update is required.

## Card update

Copy each CPU's matching `output/sd/<cpu>` contents to its own card. Keep JP1
open and reboot to load the matching SYSTEM.BIN. Deploy all editor files under
OS together: EDIT.COM, EDIT.OVL, VI.COM, VI.OVL, ELIB.OVL, FWRITE.OVL, FPICK.OVL,
EDIALOG.OVL and EPROMPT.OVL.
The editor package is version 16; FWRITE and FPICK retain version 12. ROM and
input-adapter firmware updates are not required.

Remove old root/OS/UTILS copies of BENCH.COM, SIEVE.COM, VERADUMP.COM,
VERACOMP.COM and VERAFX.COM if present; ordinary card copying does not propagate
deletions. The canonical copies now live in DIAG. Preserve unrelated user files.
[Source layout and lookup](../../../src/apps/README.md).

Use CRC32.COM for on-board file identity checks, including SYSTEM.BIN and the
changed OS files. The [deployment manifest](../../apps/APP_WORK_FILES.csv) records expected
CRC32 values for 22 files per CPU. No hexdumps are
needed. Bare VERACOMP/VERAFX and qualified `DIAG/VERACOMP` launches should still
return to a working shell. Existing capture scripts verify their files by CRC.

## Filesystem changes

Use disposable scratch names and CRC checks. Create two distinct files with
ECHO, record their CRCs, then COPY /Y the source onto the destination. The
destination must acquire the source CRC; the source must retain its CRC.
COPY /Y of a file onto its own differently cased path must report `exists` and
retain the original CRC.

For cancellation, first create a small destination and record its CRC. COPY /Y
a larger existing file (for example OS/BASIC.OVL) onto that scratch destination,
then press Ctrl-C while copying. If the command reports `aborted`, the original
destination CRC and source CRC must remain unchanged. If copying already
completed, the destination instead matches the source; a late Ctrl-C cannot
undo a published file. MOVE follows the same pre-publication protection and
only removes its source after a committed destination. Use disposable sources
for any MOVE check. No power-loss or torn-write test is requested.

## Editor changes

In EDIT, create a few lines, use the wheel in both directions, then drag over
part of a line. The selected characters should highlight. Ctrl-C/Ctrl-X use
the selection, Ctrl-V can replace a selection, and Ctrl-Z restores a cut. With
no selection, copy/cut retain their whole-line behavior.

Check the centered filename frame and single cyan footer. In Open/Save as,
verify the filename field, actual directory, Files/Dirs panes and Tab/arrow
navigation. A short wildcard pattern should filter the files; browsing must
preserve the shell's working directory.

Save an untitled buffer by typing a name and clicking OK. Open the Open dialog
and click Cancel; the document must remain. Modify a saved buffer, Ctrl-Q,
click No to keep editing, then Ctrl-Q and Yes to discard. Check that box corners
join correctly and the blue document/gray chrome remain legible. Serial ANSI
uses ASCII borders; the VERA display uses existing CP437 glyphs. File text stays
ASCII and saves normalize line endings to LF.

In VI, verify an ordinary keyboard edit/save/quit; mouse reports should be ignored.
The shared buffer transitions still need to preserve the other open document.
The controls and presentation above are accepted. The follow-up needs only
redraw-speed and global wheel-preference feedback; no repeat of the historical
full editor acceptance or emulator accuracy investigation is needed.
