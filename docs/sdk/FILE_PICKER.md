# Shared file picker

The app-side picker serves EDIT, VI and MODPLAY on both CPUs. It uses existing
OS directory, path, wildcard and input services. It has no filesystem driver,
resident ABI addition, bank allocation, write operation or CWD change.
The UI and paging logic are original project code.

## Use

- **EDIT:** Ctrl-L opens the browser. Ctrl-O still accepts a typed filename;
  Tab in that Open dialog opens the browser instead. Saving keeps its existing
  typed path dialog. Picking another file uses the existing two-buffer rules.
- **VI:** `:browse` opens the same browser; `:e path` remains available.
- **MODPLAY:** `MODPLAY` opens the browser with `*.MOD`; `MODPLAY path` loads
  directly. Browsing finishes before PCM starts. Existing playback controls and
  rates remain unchanged. Playlists and browsing during playback are deferred.

The gray panel appears on VERA and the ANSI terminal. Up/Down (or J/K) changes
selection; Enter opens a directory or selects a file. Right/N and Left/P move
between pages. Backspace goes to the parent; `/` returns to root. Escape or
Ctrl-C cancels. Tab toggles between the supplied filter and all visible files.
For serial use, set Tera Term's transmit delay to **0 msec/character**. Keep a
separate paced setting for pasting long commands when needed. A paced arrow can
cancel the dialog and leave literal `[B` text; the user confirmed zero character
delay fixes this. [Serial timing](SERIAL_INPUT.md#serial-terminal-pacing).

Directories remain visible regardless of the filter. Hidden, system, volume
and physical dot entries are excluded; a parent row is supplied when needed.

Mouse movement highlights a row, a single left click opens it, and the wheel
moves the selection. The highlighted row is the pointer target. Normal selection
changes repaint only the two affected rows. Directory/page/filter changes
repaint the bounded panel. Closing an embedded picker invalidates the editor's
shadow and restores its document without leaving the terminal session. VI's
plain colors and EDIT's blue colors are restored separately.

## Shared API and ownership

`app_file_picker(char path[OS_PATH_MAX], const char* pattern, unsigned char mode)`
is synchronous and nonreentrant. Include `app_file_picker.h`. Modes are
`APP_PICKER_EMBEDDED` (EDIT colors), `APP_PICKER_STANDALONE` (own alternate
terminal session) and `APP_PICKER_PLAIN` (VI/plain colors).

Input `path` is a starting directory; an empty string means the caller's CWD.
Return `APP_PICKER_SELECTED` replaces it with an absolute `/.../file` path.
`APP_PICKER_CANCELLED` and `APP_PICKER_ERROR` leave it unchanged. A missing or
unreadable directory is shown in the panel and can be escaped through parent,
root or cancel. Module/argument failures return ERROR. Consumers decide whether
the selected file's contents are valid; selecting all files bypasses filtering,
not the editor's ASCII/size checks or MODPLAY's format validation.

Paths use the existing 32-byte OS limit, including NUL. Absolute results need
one leading slash; oversized paths are rejected rather than truncated. Patterns
use the OS wildcard rules and fit in 13 bytes including NUL. Entries are the
filesystem's existing short names. A page holds twelve names plus flags;
directories are scanned in filesystem order with one-entry lookahead, without
an unbounded list or sorting allocation. Page offsets are checked 16-bit values.
An empty directory shows its parent, or an empty page at root.

Close any existing directory iterator before calling: the OS has one iterator.
The picker closes its iterator after every scan, including read errors, before
waiting for input. Cancellation occurs between synchronous OS operations;
this does not add mid-read filesystem cancellation. No file handle or iterator
is retained on return. Calls require text mode and a flat app context. Graphics
games can reuse the paging model with their own view, or leave graphics through
their existing session helpers before using this text dialog.

## Memory and packaging

One checked CPU-specific `OS/FPICK.OVL` is shared by all three apps. It occupies
the reserved post-boot auxiliary window **$1000–$25FF**, below the ordinary
transient image and bank window. This area contains retired boot scratch after
SYSTEM takes control; no live resident workspace is moved. Its ownership is
exclusive to the active app. It is not general RAM available for simultaneous
modules. Build/load bounds stop before resident workspace at $2600.

The maintained overlay loader is compiled for this auxiliary window in
`app_aux_overlay.c`. The editors reuse their fixed frontend loader through a
callback, allowing ELIB to invoke the picker without replacing itself. Headers,
CPU/kind, range, CRC, exact EOF and BSS initialization use the existing checks.
FPICK uses kind 13/version 12. The editor package moves together to private
version **14** because its fixed context now includes the callback. FWRITE
remains 12; BASIC remains 17 and has no new language feature or dependency.

MODPLAY loads immutable gain maps from `OS/PCMGAIN.OVL` into the same auxiliary
window **after browsing**, before loading/playing a song. This checked kind-14,
version-12 stereo data module has maps at $1100 and no BSS. Its exact layout is checked
at runtime. Portable reference tables and the data module use the same gain
definitions; independent arithmetic tests check every byte. Native mixer kernels,
gain policy and rates are unchanged. The picker must not run while PCM owns
these maps; background music needs a separate ownership/scheduling design.

EDIT/VI also reuse disjoint portions of their existing flat $4000–$41FF scratch
for the render line and temporary buffer switch, recovering fixed BSS. The work
is nonreentrant and does not nest with the loader. [Memory layout](../MEMORY_LAYOUT.md).

## Build, stage and validate

```powershell
make app_6502_EDIT app_6502_MODPLAY
make app_z80_EDIT app_z80_MODPLAY
scripts/test_file_picker.ps1 -Guest
scripts/validate_memory.ps1 -Platform all -AppComs 'EDIT.COM VI.COM MODPLAY.COM'
```

EDIT targets build matching VI/ELIB, and MODPLAY targets build the auxiliary
modules. Normal `apps_6502`/`apps_z80` staging includes them. For a targeted SD
update, deploy the matching EDIT/VI COM/OVL files, ELIB, FPICK and PCMGAIN under
`OS`, and MODPLAY.COM under `UTILS`. Existing FWRITE is unchanged. Reboot once
to discard cached older COM files. No ROM, SYSTEM or ATtiny update is required.
Refresh managed emulator images after staging. Existing MODS files are preserved.
Keep MODPLAY.COM only in UTILS; remove obsolete root, OS or GAMES copies if
present on a physical card, so they cannot shadow the updated utility.

The small fixture covers paging, filtering, root/parent behavior, exact returned
paths, empty directories, path overflow and read/open failures. Native cases
cover EDIT/VI buffers, paged selection, mouse selection, cancel, save and shell
recovery, plus short MOD playback, cached direct launch, missing picker and a
corrupt gain module. Existing extended VI and EDIT mouse checks also pass; these
are not requests to rerun old hardware suites. Logs stay under `output/logs`.
[Artifact identities and before/after sizes](../completed/sdk/FILE_PICKER_MANIFEST.csv).

## Acceptance

The picker and redraw follow-up are accepted by user report, 2026-12-06.
No hardware repeat is pending for this batch. [Archived scope, costs and hashes](../completed/sdk/FILE_PICKER.md).
