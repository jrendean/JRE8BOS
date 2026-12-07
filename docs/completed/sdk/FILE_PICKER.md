# Shared file picker closeout

Accepted by user report, 2026-12-06: after correcting the file-open redraw and
setting Tera Term to zero character delay, the user reports things look good
and requests the commit. This closes the supplied hardware handoff. The final
confirmation did not separately enumerate CPU-specific steps; automatic compiler,
native guest and memory evidence covers both CPUs. No repeat is pending for
this batch.

The shared picker serves EDIT, VI and MODPLAY. The current
[API, install instructions and reproduction commands](../../sdk/FILE_PICKER.md)
remain in the SDK guide. [Deployment identities](FILE_PICKER_MANIFEST.csv).

## Measured costs

Fresh same-flags baselines use parent `58c5faf`. MODPLAY.COM decreases from
18920 to 18768 bytes on 6502 and 19200 to 17567 bytes on Z80, after moving its
gain data out of the COM. This adds separate FPICK/PCMGAIN files on SD; it is
not a reduction of the whole installed package. The picker uses 4679/3802 bytes
of code/data and 428/402 bytes of fixed BSS (6502/Z80) in the auxiliary window.
The gain module replaces it during playback, rather than consuming another
window or any catalog/bank slots. The 512-byte app stack gates remain.

Editor fixed-context ends are $3FFE/$3B5C; EDIT UI ends are $7CF8/$73B9.
VI UI ends are $7926/$701E and ELIB ends are $7C0B/$726F. The 6502 frontend
and EDIT UI remain tight; further growth needs another measured placement or
code-space change. Resident code, ROM and firmware sizes are unchanged.

### File-open redraw follow-up

Picker drawing requires invalidating the editor shadow before OPEN dispatch.
Buffer preparation, adoption and deferred loading replace the ordinary repaint
field, so a distinct resume tag preserves invalidation across those transitions.
The terminal session stays active. The regression reproduced a stale border
before this correction; it now checks every unused character and attribute after
new-file selection, existing-buffer selection and cancellation, and VI EOF rows.
Checks wait for the completed frame rather than only its first changed line.

The corrective hardware check was limited to reopening a BASIC file and confirming
that the dialog disappeared. Earlier passed playback/input checks were not reopened.


## Accepted handoff scope

- EDIT browsing, mouse selection, retention of the unsaved buffer, cancellation
  and discard/quit through the supplied short workflow.
- MODPLAY browsing into MODS, short PROBE playback, normal completion and cancel.
- VI browser cancellation, restoration of the document/plain colors and quit.
- File-open redraw correction: whole-dialog cleanup rather than only new text.
- Tera Term zero character delay resolves serial arrows; paced paste is a separate
  terminal setting. No OS Escape timeout, ROM or ATtiny change was required.

The native regression checks all unused characters and attributes after new-file
selection, selecting an already-open file and cancellation, including VI EOF rows.
Other evidence includes model paging/filter/path/error fixtures, every immutable
gain byte, module failure/CRC and paired package memory gates. Historical long
song/CPU conformance suites are not implied by this bounded acceptance.
