# Serial SD upload physical follow-up, 2026-12-24

Current disposition: the initial serial-upload milestone passes software and
both-board functional checks. After the later
[UART/input/shell follow-up](../hardware/Z80_CONSOLE_STABILITY_20261224.md) and
the owner's successful keyboard-only report, the owner directs that the Z80
stability issue be considered solved for now. Cause unknown; no production fix
is claimed. The chronological failures below remain evidence, not pending
requests to repeat tests. No board update or further stability test is required
unless the symptom recurs.

The updated cards booted at root prompts: COM3 is the 6502 and COM4 is the
Z80, both at 38400 baud with JP1 open. All 13 handoff file CRCs on each card
initially matched the preceding manifest. File validation uses CRC32.COM;
file contents are not hexdumped. CPU ROM programming and visual acceptance followed this SD test.
See [the board confirmation](../WORK_STATUS.md#physical-rom-and-basic-confirmation).

## Multi-sector cluster correction

The 6502 passed the complete physical upload sequence. The Z80 initially
reported the correct incoming CRC for a 769-byte file but its stored CRC
differed. Files through 512 bytes matched; a 513-byte file reproduced the
boundary failure. Both physical cards report FAT16 with 2048-byte clusters.
The earlier guest fixture used 512-byte clusters.

A four-sector-cluster guest image reproduces the stored-data defect. The
z88dk `-SO3` output for the writer's `data_idx += copy_count; if (data_idx >=
length)` sequence omits the accumulator high-byte reload before `sbc`.
It prematurely ends the current cluster's sector loop. The corresponding
`-SO0` output retains that reload. Since each copy is bounded by the remaining
length, testing exact equality preserves the intended algorithm and avoids
the faulty optimization without disabling optimization for the whole writer.

The deterministic image builder now accepts one, two or four sectors per
cluster; its one-sector default produces a byte-identical image for the same
input. SD-upload guest tests default to four sectors, matching the cards.
All 21 scenarios pass on each CPU with this geometry, including maximum size,
independent stored-byte comparison, cancellation, retries and result replay.
The FAT write-service tests also pass on both compilers.

SDRECV, ECHO and the dynamically loaded FWRITE overlay are rebuilt for both
CPUs. Memory gates pass with unchanged boundaries and ABI. The 6502 FWRITE
image/BSS are 14505/559 bytes, ending at `$7CD8`, 40 bytes below its limit;
the Z80 figures are 12602/563, ending at `$756D`. All six corrected files have
already been installed over serial and independently verified by on-card CRC.
Their identities, including the newly listed FWRITE overlays, supersede the
earlier [deployment manifest](SD_UPLOAD_FILES_20261224.csv).

The Z80 bootstrap used a cluster-aligned temporary copy of the corrected
receiver, checked by CRC before execution. It then installed the normal
receiver. No ROM or VERA flash operation was involved.

## Current physical result

The corrected 6502 receiver passes all 21 recorded physical checks: create,
overwrite refusal, explicit replacement, empty file, damaged-frame and duplicate
recovery, repeated commit/DONE and late cancellation, cancellation during data
and before publication, wrong whole-file CRC, PC reconnect/cancel, and a
65535-byte stored-file CRC. Its upload scratch directory is removed and the
root shell is restored.

The corrected Z80 passes the same smaller-file and error/retry/cancellation
checks, retaining the existing destination where required. Its first 65535-byte
test returns FAT status 4 (SD I/O error), followed by silent serial shell probes.
After the user power-cycles both boards, a diagnostic retry reaches all 65535
bytes, reports success and returns to the shell. CRC32.COM independently reads
the expected `A113DDF0` from that file. A second full transfer using the production
PC script also passes, with the same independent stored CRC (162.7 seconds).
The final complete sequence, including cancellation followed by the maximum
file, also passes all 21 checks and restores the shell. That is three successful
65535-byte transfers after the power cycle, each independently read back with
CRC32.COM. The first SD error is retained as an observed, currently unexplained
failure; it was not reproduced in the repeated sequence. The bounded functional
cases pass, but the later console stall below keeps a stability follow-up open.

After all 14 final Z80 deployment CRCs pass, cleanup begins with
`DIR A:/UT440130`. The echo stops at `DIR A:/UT4401`, followed by twelve `C`
characters and spaces; no prompt follows. Ctrl-C/Enter and a slow STATUS probe
receive no response. This happens while entering a command, before its Enter
and before any cleanup deletion, so it is not isolated to a maximum-file write.
Serial traffic is stopped and the owner is asked what the display shows.
At that point the initial `UT440130` and `UT07E295` diagnostic directories remain; the final
accepted upload/editor/utility runs have removed their own scratch directories.
The cause remains unknown; subsequent recovery is recorded below. Do not count this
as a fully closed hardware stability result or an established SD-only fault.

### Recovery and continuous-session follow-up

The owner confirms the display stopped at `A:\>dir a:/ut4401` and that the local
keyboard is also unresponsive. Serial Enter does not recover it. This establishes
a wider console stall, without proving where the CPU is waiting. After the
owner resets the Z80, STATUS and both retained directory listings work. All
exact diagnostic files and both old directories are then removed successfully;
the root listing returns to its original nine entries.

A single open serial connection completes 128 consecutive read-only commands:
STATUS, DIR of OS/root, SYSTEM.BIN CRC, HELP and numbered ECHO results. The
saved transcript independently verifies every command body and all 128 prompts,
with no unknown commands. This is one boot/session without snapshot resets.
The emulator likewise passes a 128-command continuous prefix, checking expected
results, no UART overrun and no bank mapping leak. Its longer diagnostic process
is intentionally stopped after that verified prefix; no 512-command pass is claimed.
This addresses a coverage gap: the existing upload cases reset a snapshot before
each scenario, whereas the physical checks run sequentially.

After the physical serial session closes, the next connection gets no echo or
prompt for its initial DIR. No new file or diagnostic app has been transferred.
This is another unresolved serial-console failure, and a reset is requested.
Port closure/reopening is a candidate boundary to test, not an established cause.
The owner is also asked whether RTS/CTS/DTR are connected or only TX/RX/ground.

A temporary 506-byte read-only diagnostic successfully checks the full Z80
resident SYSTEM image in the emulator against the independent file CRC
`C3B93AE1`. Its range is `$8400` plus 26824 bytes; the map has no initialized
mutable data sections in that image. It reads RAM and returns only a CRC,
without dumping contents or modifying resident memory. It has not yet run on
the board. A persistent-port probe is prepared to compare this checksum before
and after editor bank/cache use, then explicitly test port reopening once the
board is reset. No additional production code change or speculative fix is made.

New evidence: `z80/cleanup-after-reset.log`, `reset-inspection.txt`,
`console-stress-physical.json` and transcript, `console-stress-guest.json`, and
the empty-response `ram-check-console.txt` under the same log root. The temporary
probe's emulator evidence is under `output/experiments/sd-upload-physical-20261224/syscrc-guest/`.

### Persistent-port and vector follow-up

The owner confirms TX/RX/ground-only serial wiring and that the physical reset
button normally works, but power cycling is needed during these stalls. After
power cycling, the persistent-port probe passes four complete SYSTEM RAM CRCs
(`C3B93AE1`): before editor use, after VI, after EDIT and after 64 further STATUS
commands. The editor changes are independently verified on disk, and its scratch
files are removed. Five quick reopen cycles, another 24 reopen cycles after
0.5/2/5-second gaps, and open-port idle periods of 5/15/30 seconds all pass.

A matched longer comparison reproduces a failure: STATUS completes after 90
seconds with the port open, but stops at `sta` after 90 seconds closed/reopened.
No SD operations occur in that comparison. Port closure is an observed boundary,
not an established electrical or software cause.

To investigate possible vector corruption, a read-only probe records RESET
`5DB0B2A8` for `$0000-$00FF`, OSVEC `ACAACC8F` for the 108-byte table at `$FD00`,
GATE `5FC6310A` for the three-byte jump at `$FD80`, and SYSTEM `C3B93AE1`.
The OS-vector and gate values independently match a reconstruction from SDK
field order, `os_init` assignments and the linked SYSTEM map. The probe's four
CRCs also pass an independent host-RAM oracle in the emulator.

The temporary raw-UART controller initially expects the wrong line ending and
does not establish a valid heartbeat; recovery gets no serial response, and the
owner reports a blank VERA display with video signal. This is not a passing raw
UART comparison or evidence isolating a particular driver. After power cycling,
the vector/code references still match and the two raw-probe files are removed.

A later ordinary VI save reports Written, but the vector/editor observer then
times out awaiting the shell. Its prompt parser is stricter than the earlier
UI observer, so that timeout alone cannot establish a new CPU freeze. Subsequent
Enter/quit recovery gets only partial `JRE8BOS` text and no working prompt. No
post-failure RAM/vector snapshot is obtained. The `VC1EE89D` scratch directory
with VECCHK.COM and ONE.TXT remains pending cleanup after power cycling.

The reset design clears ROM-disable on physical reset; if reset reaches both
CPU and MMU correctly, overwritten RAM vectors alone should not prevent ROM
boot. Installed-board reset/clock/MMU behavior at failure has not been captured,
and corruption at the actual failure is not ruled out. The stability issue stays
open; speculative production changes are not made. Evidence includes
`persistent-*`, `idle-*`, `long-idle-*`, `vector-reference.json`, `vectors-*`,
`raw-*`, `final-probe-cleanup.txt` and `vector-editor-*` under the Z80 log folder.

The separate [PC readback change](SD_UPLOAD_PC_READBACK_20261224.md) passes its
affected fixtures and actual create/replace/empty/refusal workflows on both
boards, plus maximum-size and cancellation checks on 6502.

A later [UART/input isolation follow-up](../hardware/Z80_CONSOLE_STABILITY_20261224.md)
establishes valid direct-UART and resident-input heartbeat baselines on the
powered Z80. Both pass matched 90-second open/closed port intervals, return to
the shell and preserve same-boot RAM CRCs. Their cleanup removes the retained
`VC1EE89D` files and new temporary probe files. The low-page `RESET` CRC is a
per-boot RAM observation, not a cross-boot initialized-vector reference. Earlier
stalls remain unresolved; these passing runs do not establish their cause.

Both emulator VI save workflows pass with four-sector clusters and the corrected
writer. Both physical boards' VI and EDIT checks also pass: each loads two multi-sector
text files, saves both, switches buffers, exits and matches independent stored
CRCs. The successful checks pace typing and wait for overlay load/save completion;
an earlier observer sent commands before those operations had finished. A
subsequent one-save probe records `Written` before the user's power cycle.
Each accepted editor run removes its scratch directory. Existing visual, mouse,
redraw and wheel-preference acceptance is not reopened.

All 28 final deployment-file CRCs match on both boards, including the corrected
writer overlay. Both boards' scoped capacity utility checks also pass: MKDIR, TOUCH,
ATTRIB set/clear, REN, DEL, RMDIR, STATUS and updated HELP, with empty-file CRC
checks before/after rename and cleanup of the private directory. Earlier
interrupted editor-test directories are removed; the root listing is clean.

The PC companion now includes received byte count and running CRC in a failed
DONE result, so a future media error can be diagnosed without a memory dump.
A simulated mid-transfer SD failure verifies this diagnostic, no publication
and a closing handshake; the complete affected PC-client fixtures pass.
The final `make test` lane passes all 11 groups with exit status zero, recorded
by `final-root.pass`. It covers the corrected native writer and image-builder
changes. The later PC diagnostic addition passes its affected host-client
fixtures separately; unrelated root groups are not restarted. Both new
four-sector editor guest checks and all 42 four-sector upload scenarios pass.
The emulator core itself is unchanged, retaining the preceding 32 passing host
checks. Both ordinary emulator SD images are refreshed from the corrected SD
folders, and all 30 deployment-source hashes and 28 staged SD copies are checked
when refreshing the local combined bundle.

Evidence: `output/logs/sd-upload-physical-20261224/`, including initial file
CRC tables, `cluster4-baseline.log`, both `guest-*-cluster4.log` files,
`fat-services.log`, memory reports, per-CPU upload events and installation
CRC logs. The 6502 `accepted.json` identifies the final corrected receiver run.
Compiler listings and the default-image identity comparison are retained under
`output/experiments/sd-upload-physical-20261224/`.

The code/regression batch is `a8f2309`. The final software lane and scoped
physical functional cases pass. The later Z80 console-stability investigation
is resolved for now by owner acceptance, as recorded above.
Both boards subsequently passed the separate [ROM and font check](../WORK_STATUS.md#physical-rom-and-basic-confirmation).
Neither board needs another card update for this correction:
all six rebuilt files were installed and verified over serial.
