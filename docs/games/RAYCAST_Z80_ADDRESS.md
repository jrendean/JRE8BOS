# RAYCAST Z80 address setup and ready-command pacing

2026-12-09. Follow-up to the [wall/coverage/arithmetic pass](RAYCAST_Z80_SPANS.md),
authorized by the user to investigate address setup, render bookkeeping and
pacing. This batch retains measured changes in all three areas. The normal
viewport is unchanged; the 6502 package and both OVLs remain byte-identical.
The frontend/module interface stays at revision 8.

## Implementation and measured selection

**Address transport:** the optional C interface
`app_platform_vera_write_regs8(pairs)` sends exactly eight register/value pairs.
The Z80 leaf performs only bounded raw I/O, preserving IX/IY and the source.
Register indices, values, ordering, CTRL selection and increment policy remain
in shared C. The portable C transport is retained and tested; assembly has no
hardcoded address-port/CTRL sequence. This is an app-linked helper with no
resident OS ABI or firmware change.

**Bookkeeping:** `rc_columns_begin` prepares the two address-port sequences once
per render batch. Mode, stride, middle address bytes and register indices remain
constant through the frame; per-column code updates only the two low bytes.
This removes repeated mode selection, promoted address calculations and several
C/native argument adapters. Callers must keep `rc_column_half` stable until the
batch ends, then begin again after a mode change. Existing game callbacks queue
mode actions without applying them during rendering, and leave CTRL zero.
The guest trace continues checking CTRL at every column entry.

**Pacing:** the selected Z80 `rc_wait_video` path returns immediately when active
play already has sampled commands waiting. The existing consumer still handles
at most eight commands per batch, and finishes the current picture before
applying them. It produces no new commands and changes no simulation clock:
sampling remains every six video events. Paused/title/terminal states retain the
bounded video wait. Stable release, bounded work and complete-frame drawing are
preserved; frames are not restarted when new input arrives.

The frozen benchmark separates address/bookkeeping gains from the added pacing
change. Mean of two trials, emulated 10 MHz:

| Selection | 40 render / picture | 40R render / picture | Paced 40 | Paced 40R |
| --- | ---: | ---: | ---: | ---: |
| Fresh preceding baseline | 182.24 ms | 164.51 ms | 17 pictures / 3.445 s | 19 / 3.453 s |
| Register packet + hoisting | 177.31 ms | 159.53 ms | 18 / 3.466 s | 20 / 3.527 s |
| Packet + ready commands | 177.31 ms | 159.53 ms | 18 / 3.385 s | 20 / 3.391 s |

Each paced trial consumes the same 32 commands and reaches the same pose/health
with zero drops. Address scope in the first 32-render trial falls from 3,223,040
to 1,653,760 cycles, about 49%; setup work remains in the timed window.
Packet-only drawing completes more pictures but takes longer to finish the turn
sequence. Removing the redundant queued-command wait preserves the extra
pictures and shortens completion time. Rendering throughput and turn duration
are reported separately rather than treating either as the other.

## Physical Z80 results

The user installed `output/sd/z80/GAMES`. COM4's directory lists RAYCAST at
17,559 bytes and RAYBENCH at 17,591 bytes. The automatic board comparison passes
all eight trials and returns to the root prompt. Mean of two trials:

| Physical measurement | Before | Selected |
| --- | ---: | ---: |
| Fixed 32 poses, 40, average per render | 182.2 ms | 177.2 ms |
| Fixed 32 poses, 40R, average per render | 165.1 ms | 159.4 ms |
| Paced 40, pictures / 32 commands | 17 | 18 |
| Paced 40R, pictures / 32 commands | 19 | 20 |
| Paced 40, total elapsed | 3.449 s | 3.393 s |
| Paced 40R, total elapsed | 3.447 s | 3.391 s |
| Paced 40, completed pictures/second | 4.93 | 5.31 |
| Paced 40R, completed pictures/second | 5.51 | 5.90 |

Render time improves about **3%**, and paced picture frequency about **7–8%**.
Both repetitions retain 32 commands, matching final model state and zero drops.
Z80 remains below ten complete pictures per second in this scene.

UART marker receipt includes transmission, 5 ms host polling and scheduling
jitter. The two 40R fixed-render windows differ by about 33 ms out of 5.1 s;
these are approximate multi-second wall measurements, not exact hardware cycles
or scanout latency. Physical 80 mode and other scenes are not timed here.

## Validation and memory

Native/reference register-batch probes pass in full and half modes on both
emulated CPUs, checking all 128 KiB of VRAM, exact viewport write counts, source
page crossing, untouched rows/tails, CTRL and DATA1 restoration. The C reference
uses the same prepared register data. The ordinary C setup remains selectable
for whole-game comparison. Existing 6502 unindexed MMIO transport is unchanged.

The complete Z80 guest and missing/corrupt-module suites pass. Held input in
80/40/40R produces 19–20 steps over the prescribed two-second stream, drains
queues, releases stably and drops no steps. Combat, actor removal, hit lifetime,
attacked/shot audio, damage directions, settings, help/pause/mode transitions,
cached launch, cancellation and palette/PSG/console cleanup pass. Normal viewport
hashes match. Benchmark checks also retain full/half image equivalence, no timed
SD reads, cancellation and cleanup.

Open-room, near-wall and five-actor scene probes improve in all three modes.
For example, the maximum of three 40R five-actor turns falls from 208.5 to
203.6 ms at 10 MHz. These are sampled maxima, not guaranteed worst cases.
The full guest's separate 80-mode walking sample is 192.7 ms, versus 197.5 ms
before this pass; its 40R sample is 149.7 ms, versus 154.7 ms.

COM grows by 124 bytes to 17,559. The 16-byte packet moves Z80 BSS end from
`$7D5A` to `$7D6A`, leaving **150 bytes** below `$7E00`; RAYBENCH ends at `$7D6C`.
Full-game minimum SP remains `$8185`; benchmark minimum remains `$818E`.
The engine still ends at `$2153`. No stack reserve, memory window, CPU clock,
IRQ policy, emulator device, ROM or SYSTEM was changed. The 6502 binaries match
their baseline, so prior 6502 acceptance is reused without another board update.

## Evidence and reproduction

[Timings](RAYCAST_Z80_ADDRESS_TIMING.csv),
[exclusive phase costs](RAYCAST_Z80_ADDRESS_COST.csv),
[scene samples](RAYCAST_Z80_ADDRESS_SCENES.csv),
[physical trials](RAYCAST_Z80_ADDRESS_PHYSICAL.csv),
[viewport hashes](RAYCAST_Z80_ADDRESS_VIEWPORT.csv),
[artifact identities](RAYCAST_Z80_ADDRESS_ARTIFACTS.csv), and
[source identities](RAYCAST_Z80_ADDRESS_SOURCES.csv) record this selection.
The fresh baseline and its physical CSV were saved under
`output/tests/raycast-z80-address/baseline` before implementation. Older evidence
is retained rather than overwritten with new measurements.

App-only build:
`make -o system_6502 -o system_z80 app_6502_RAYCAST app_z80_RAYCAST app_z80_RAYBENCH`.
Copy the new RAYBENCH into the staged Z80 GAMES directory, then run
`scripts/build/stage_raycast.ps1`. The user copies that folder to SD; there is no ZIP
handoff. `RAYCAST_Z80_SETUP=c` restores the preceding per-column setup and
`RAYCAST_Z80_PACING=wait` restores the preceding wait behavior for comparison.

`scripts/performance/profile_raycast_z80_next.ps1` accepts
`-Root output/tests/raycast-z80-address -LogPrefix raycast-z80-address` to isolate
this investigation. Frozen cases are `baseline`, `packet` and `queue-ready`;
`-Scenarios -Frozen` runs their game scene probes where recorded. Use a PowerShell
array for multiple overrides, for example
`-MakeOptions @('RAYCAST_Z80_SETUP=packet','RAYCAST_Z80_PACING=wait')` for packet-only.
Selected defaults enable both packet setup and ready commands. Historical
images/maps remain necessary for exact reproduction of saved measurements.

`scripts/test/test_raycast_native.ps1 -Kernel columns -RegisterBatch` and
`-Kernel half-columns -RegisterBatch`, each also with `-Reference`, run the
focused transports. `scripts/test/test_raycast.ps1` incorporates this matrix;
`-GuestOnly -Faults -Machine z80` runs production gameplay/fault checks.
Physical measurement uses `scripts/performance/profile_raycast_boards.ps1 -Machine z80`.
Frozen physical CSV/transcript are
`output/tests/raycast-z80-address/selected-physical.{csv,txt}`;
`scripts/performance/report_raycast_z80_address.ps1 -IncludePhysical` publishes the evidence.
