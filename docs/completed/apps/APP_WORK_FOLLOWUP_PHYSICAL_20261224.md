# Redraw and wheel follow-up on both boards, 2026-12-24

The user updated both cards and left COM3/6502 and COM4/Z80 at their prompts.
The deployed code package is `b4ec2bc`, with manifests/handoff at `c21790a`.
[Thirty-two observations](APP_WORK_FOLLOWUP_PHYSICAL_20261224.csv) preserve the checks
and both failed nonroot saves. Raw transcripts are under
`output/logs/app-followup-physical-20261224/`.

## Established on both boards

- All five changed files per CPU match the update CRC32 manifest: SYSTEM.BIN,
  HELP.COM, EDIT.COM, EDIT.OVL and EDIALOG.OVL. No hexdumps were used.
- HELP lists both global wheel commands. ECHO writes INVERT, NORMAL and an
  invalid nine-byte INVERTXX setting with the expected file CRCs; each resident
  reload and MEDIA REFRESH returns to a working root prompt. This establishes
  storage/reload stability, not actual wheel direction.
- The OS-directory Open dialog emits 2,096 serial bytes. A selection change
  emits 119 bytes and writes text only to its old/new rows. Paging emits 436
  bytes and writes only the list panes. Unchanged frame/buttons receive no
  text writes. These are observed serial-output counts, not physical CPU timings.

The first serial observer mistakenly treated lowercase `h` (cursor visibility)
as uppercase `H` (cursor position) because PowerShell comparisons ignore case
by default. The corrected observer accepts the original captured selection;
only affected redraw/workflow checks were repeated. Temporary preference files
were removed, restoring their original absence before manual feedback. Both
scratch directories were removed after verifying their original note CRCs.
Both ports are released and both boards were left at root prompts.

## Separate filename correction

The nonroot save check exposed [the shared editor path bug](EDITOR_CWD_PATHS_20261224.md).
It is reproduced in the emulator; it is not an emulator fidelity discrepancy.
The later `3957384` correction now passes changed-file CRCs and nonroot EDIT/VI
load/save on both boards. That later acceptance has its own physical observations;
the failed saves above remain evidence for the preceding `b4ec2bc` package.

The user confirms perceived redraw speed, actual wheel inversion and persistence
across reboot work on both boards, 2026-12-24. This closes the redraw and global
wheel-preference follow-ups. Their acceptance does not need repeating for the
separate filename correction, whose scoped physical checks are now complete too.
