# Integer BASIC candidate evidence

Archived 2026-12-02: the selected integer milestone is now accepted on both systems. This earlier candidate's hashes, failures and requests remain historical; later completed reports resolve them.

This is historical evidence for an earlier candidate, not the current hardware
test request. Input findings recorded here were resolved by later
[completed milestones](README.md). The [release checklist](BASIC_RELEASE_CHECKLIST.md)
records the now-completed gates; reuse accepted unchanged behavior instead
of repeating this report's old procedures after every patch.

Candidate source: `8551581afdfb2a79eabc9826cfc803db993f5094`, 2026-11-29.
The [SHA-256 manifest](BASIC_RELEASE_MANIFEST.csv) identifies all eight files
per CPU. Frozen copies matched the staged SD packages at the start of the sweep.
The sweep exposed two issues; the cancellation fix below produces a separate
follow-up package rather than altering these frozen files.

## Reproduction

```powershell
scripts/test/test_basic.ps1 -Guest
scripts/test/test_media.ps1
scripts/test/test_psg.ps1
scripts/validation/validate_memory.ps1 -AppComs 'BASIC.COM VI.COM GAME.COM TEXTDEMO.COM'
scripts/test/test_basic_release.ps1
```

The release runner freezes BASIC, checks its hashes, enables the existing
read-only stack trace and runs isolated copy-on-write SD guests. Both machines
simulate 10 MHz with IRQ inputs disconnected. SYSTEM/ROM, examples, bank probes
and the guest executable come from the current build; build those before running.
Per-case logs identify their isolated image; the base-image hash must remain
unchanged. `-ResumeRoot` reuses a verified snapshot at the same source revision.

Thirteen simulator and thirteen native language fixtures pass, including
allocation/storage failures, string/array boundaries, parser/control depth,
transactional load/save and cancellation. Both-compiler shared media, bitmap
text and sprite-resource tests pass. All 17 PSG diagnostic scenarios pass on
each compiler. Production memory/region validation passes on both CPUs.

## Guest coverage

The runner covers normal/max-source save/reload, banked flow and INPUT/READ,
numeric arrays, strings, string INPUT, functions/conversions, mixed string-depth
errors, extended string arrays and allocation failures, device queries,
conditionals, shared input/graphics/audio cleanup, controls, loss/recovery,
transport, bitmap text, sprites, device batching, source/cache context, stack
stress and warm PRINT. Each of seven modules also receives all five faults:
missing, payload corruption, wrong CPU, truncation and CRC-valid old version.
Writer/I/O failures must preserve source and return to the shell.

Local evidence directories:

- `output/tests/basic/release/3282daab797149d58193468c1a14efd3`: 6502, resumed
  after the original cold-start controls failure; original failure log retained.
- `output/tests/basic/release/56d802cd81824ae9988752f196c14dab`: Z80.
- Host/media/PSG/memory logs: `output/basic-release-*.log`.

The completed [per-case results](BASIC_RELEASE_RESULTS.csv) record **114 passes
and two failures across 116 cases**: 57/58 on each CPU. All 70 module-fault cases
pass. The failures are 6502 `controls-steady` and the frozen Z80 `string-input`
case. The latter is corrected and passes in the follow-up below; sustained
6502 input remains unresolved. The additional original 6502 cold-start failure
is retained as a diagnostic log outside the 116-case matrix. Both frozen
package manifests remain unchanged after the sweep.

## Observed stack limits

The function and mixed-depth error cases reach deeper than the earlier synthetic stress test.
Read-only traces check the existing reservations; no guest canaries, instrumentation
or emulator changes are introduced. Representative maxima, also reproduced in
the cancellation follow-up, are:

| Stack | Observed use | Remaining reservation |
| --- | --- | --- |
| 6502 C software | 382 bytes below `$7F00` | 130 bytes above `$7D00` |
| 6502 CPU | 84 bytes including inherited calls; 58 additional | 172 bytes of page one |
| Z80 shared CPU | Minimum SP `$801A`; 700 bytes below entry `$82D6`, 998 bytes from `$8400` | 26 bytes above `$8000` |

The Z80 uses its existing `$8000..$83FF` system stack; the common 512-byte app
build gate is not that stack's measured use. Its remaining margin is tight and
must be remeasured after changes. Current systems have no wired interrupts.
On 6502, c_sp is zero-page `$00`; sampling at calls/returns/direct stack accesses
avoids interpreting a paired-byte pointer update as an allocation. These samples
cover deep expressions/functions, logical call/loop bounds, strings, INPUT/READ,
LOAD/SAVE, graphics/resources, errors and cancellation; they are not a formal
worst-case proof for every program or future interrupt configuration. The failing
controls cases abort before BASIC returns and supply no completed stack report.

## Retained input-rate finding

The 6502 `controls` cold-start test fills the emulator adapter's 15-packet queue
while injecting at 80 Hz. A separate `controls-steady` test waits for the final
banner and 40,000,000 CPU cycles before injecting the
same 600-report workload; that also fills the queue. The original cold-start
test is preserved. The new variant preserves exact movement totals, wheel,
button and zero-loss assertions; it does not turn the failure into a pass.

An independent 6502 `transport` probe measured 302,000 cycles for its first
packet and 284,000/283,000/283,000 for the next three, in a running BASIC loop.
At 10 MHz that is about 28 ms per warm packet, versus 12.5 ms between 80 Hz
arrivals. This explains why that workload cannot sustain the injected rate.
It is an emulated workload measurement, not a physical-board throughput claim
or proof of which individual instruction/device model is responsible.

Follow up with matched hardware measurements and profile capture/checkpoint
frequency, overlay/bank-copy stalls and input transport before selecting a fix.
The existing 6502 path reads/restores whole modules, while Z80 also captures
input between chunks and coalesces mouse movement. Keep this difference visible
in performance and emulator-accuracy investigations. Lower-rate functionality
and sparse input checks do not establish sustained 80 Hz acceptance.

## INPUT cancellation follow-up

The frozen Z80 `string-input` case timed out after 1,200,000,000 cycles. Its
serial trace showed `changed` from a cancelled INPUT prefixed to the next
255-character value, producing an overlength retry. Priority cancellation had
returned before consuming those queued characters. Shorter INPUT checks alone
had missed this interaction. The original failure remains in the sweep results.

The frontend key callback now discards its pending edit characters when INPUT
consumes Ctrl-C. The prior value remains intact. The existing test cancels
`changed`, then enters 255 bytes; it guards this regression without changing
the accepted limit or weakening an assertion. Hardware reproduction steps are
in [the INPUT reference](../BASIC_REFERENCE.md#input).

The [follow-up package manifest](BASIC_INPUT_CANCEL_MANIFEST.csv) identifies the
parent revision above plus this `basic_app.c` fix. Only BASIC.COM changes on
each CPU; all fourteen overlays remain byte-identical. Each frontend grows six
code bytes, with unchanged BSS: 6502 image 4,214/BSS 632/end `$3FEE`, leaving
18 bytes below `$4000`; Z80 image 3,685/BSS 638/end `$3DE3`, leaving 541 bytes.
No ABI, overlay format, memory reservation or guest language limit changes.
The production region/stack gates pass on both CPUs.

All twelve focused follow-up guests pass: `string-input`, `io`, `services`, `functions`,
`stack-stress` and `string-depth` on both CPUs, with stack tracing. Logs are
`output/basic-input-cancel-tests-<cpu>.log`. These focused checks are separate
from the original frozen-candidate matrix; they do not claim a complete new
release sweep or resolve the sustained-input finding. The updated BASIC.COM
files are staged in both CPU SD trees and the managed emulator images are refreshed.

Hardware follow-up, 2026-11-29: the user confirms the supplied INPUT cancellation
checks work: cancel an unsubmitted string entry, preserve the prior value, accept
a fresh entry without the cancelled prefix, and cancel/retry numeric input.
This closes the focused cancellation regression's hardware check; it does not
establish sustained input throughput, a physical 255-byte boundary test or audio acceptance.

## Timing, memory and remaining acceptance

[MEMORY_REVIEW.md](../../completed/performance/MEMORY_REVIEW.md) publishes this format-13 candidate's
before/after cold/warm cycles, module/SD/copy counts, COM/overlay/BSS sizes,
14-bank/four-slot peak and rejected RLE experiment. Reproduce timing with
`scripts/performance/profile_basic.ps1 -IncludeDevice`; retain the before-memory snapshot.
Those simulated cycles are distinct from physical elapsed time.

At the time of this candidate, the [release checklist](BASIC_RELEASE_CHECKLIST.md)
remained open for input, final physical checks and 6502 audible PSG acceptance.
Later input acceptance is recorded in the completed reports; audible testing
is still paused.
Amplifier bring-up is complete by user report, 2026-11-30: both channels work
after correction of a likely bad connection. Normal/error/Ctrl-C mute and
recovery are accepted on Z80; repeat on 6502. The
[short guide](../../audio/VERA_AUDIO_QUICKSTART.md) retains the final hookup and test steps.
