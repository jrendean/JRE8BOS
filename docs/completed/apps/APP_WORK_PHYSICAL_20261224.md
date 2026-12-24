# Application physical verification, 2026-12-24

Source package: `3238b51d33f3491a0eb5fe90e5e350ce6b657550`. The user updated
both cards and powered both boards. COM3 is 6502; COM4 is Z80; shell transport
is 38400 baud, 8N1, without flow control. No ROM or adapter update was needed.

That package passed the full root suite, 32 editor guest workflows and 32 host
checks before deployment. Fresh main builds matched all twenty prototype editor
artifacts byte for byte. Logs are under `output/logs/editor-dos-final/` and
`output/logs/editor-dos-parallel/`; these are historical package results.

The [physical observations](APP_WORK_PHYSICAL_20261224.csv) contain 44 matching
file CRC32 results and 24 passing workflow observations. Expected file identities
were recorded in the deployment manifest at that source revision (the active
[deployment manifest](../../apps/APP_WORK_FILES.csv) advances with later packages).
File contents were checked
by CRC32, without hexdumps. Raw serial transcripts are under
`output/logs/app-physical-20261224/`.

## Passed on both boards

- All 22 package files per CPU match, including SYSTEM.BIN, STAGE0.BIN, both
  editors, ELIB, FWRITE, FPICK, EDIALOG/EPROMPT and the DIAG applications.
- COPY /Y replaces an existing destination while retaining the source CRC.
  A differently cased alias of the same file is refused with `exists` and
  retains its CRC. ECHO append retains the prefix and adds the expected line.
- Ctrl-C during COPY and MOVE produced `aborted`. The old destination CRC
  remained unchanged; MOVE also retained its source CRC. SYSTEM.BIN, used as
  the read-only source for a disposable larger file, retained its original CRC.
  These observations establish prepublication abort behavior; the exact sector
  reached was not instrumented.
- Completed MOVE /Y published the expected destination CRC and removed its
  disposable source.
- VI keyboard editing, saving, loading a second file and returning to the
  first buffer preserved the expected CRCs of both saved files.
- EDIT exercised Save as, Open cancellation, Find, discard-No, save and quit
  through serial. Both EDIALOG and EPROMPT executed on real hardware; the
  resulting text file had its expected CRC.
- Bare `VERACOMP` and `DIAG/VERACOMP` both launched, reported controlled-register
  restoration and returned to the root shell. The legacy-alias directory scan
  required no removals. Final root DIR commands succeeded.
- Only newly created, previously absent scratch directories were written.
  Their exact test files and directories were removed after verification.

## Display and mouse feedback

The user watched both VERA displays during these runs and accepted EDIT and VI's
appearance on both systems on 2026-12-24.

The user confirmed wheel scrolling, drag selection and mouse-operated dialog
buttons work on both systems. This closes functional acceptance of this package.
The user also reported slow Open-dialog/list redraws and requested a persistent,
system-wide wheel-direction preference. Those are separate follow-ups in
[NEXT_WORK](../../NEXT_WORK.md); this record does not claim their acceptance.
Both boards were left at their root shell prompts, with serial ports released.
