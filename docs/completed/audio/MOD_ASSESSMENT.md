# Initial local MOD corpus assessment

Current playback work is documented in [MODPLAY](../../audio/MODPLAY.md). The wider-file
mono and stereo baselines are hardware-accepted on both boards. The current
3/4/EA/EB/EE, live-display and optimization batch is also accepted for its two
focused hardware checks on both systems (2026-12-04); see [performance](MODPLAY_PERFORMANCE.md). The inventory and
unmeasured statements below describe the original assessment, not current
implementation status. Software evidence is tracked in MODPLAY_RESULTS.csv.

Read-only inspection, 2026-12-02. Four original files were inspected and their
SHA-256 hashes were unchanged afterward. No playback, decoder conformance,
CPU throughput or audible test has been performed. The 694 KB example is not
in this initial sample set.

## Observed files

All four have `M.K.` signatures and structurally complete 31-sample/four-channel
layouts under the initial inspector. This is consistent with the baseline
recognized by the [libxmp MOD loader](https://raw.githubusercontent.com/libxmp/libxmp/master/src/loaders/mod_load.c);
signature/layout alone does not prove tracker identity or playback fidelity.

| File | Bytes | Orders / stored patterns | Sample bytes | Largest sample | Effect IDs |
| --- | ---: | ---: | ---: | ---: | --- |
| 1979AA.MOD | 3,073 | 1 / 1 | 956 | 956 | F |
| AIRWOLF!.MOD | 121,555 | 21 / 21 | 98,958 | 64,204 | 0, C, F |
| STARWAR.MOD | 49,477 | 16 / 16 | 32,000 | 9,700 | C, D, F |
| TAKME.MOD | 196,625 | 42 / 37 | 157,644 | 64,204 | 2, 9, A, C, D, F |

Effect IDs are hexadecimal: 0 arpeggio, 2 pitch slide down, 9 sample offset,
A volume slide, C set volume, D pattern break and F speed/tempo. These names
follow [libxmp's effect definitions](https://raw.githubusercontent.com/libxmp/libxmp/master/src/effects.h).
Zero-effect/zero-parameter no-ops are excluded from the inventory. No E extended
effects were found in stored patterns. This is corpus coverage, not permission
to ignore other effects in an eventual general-purpose player.

Every file has the same nine trailing bytes after the declared pattern/sample
payload: `00 11 55 33 22 11 01 02 00`. Their origin is unknown. They do not imply
truncation; keep originals intact and define bounded trailer tolerance in the
loader. No invalid instrument IDs, unusual sample volume/finetune fields or
out-of-range declared sample loops were flagged in this pass.

1979AA has one nonempty, looped sample; AIRWOLF has 8 nonempty samples and no
active sample loops; STARWAR has 5 nonempty samples and no active sample loops;
TAKME has 11 nonempty samples, three with loops. Refer to the generated JSON for
the authoritative per-sample inventory. Periods span 113..1143 across the set;
avoid hard-coding an unnecessarily narrow note/period range.

## Memory and performance implications

The current pool has 24 application banks of 16 KiB: 384 KiB before a player's
buffers and metadata. Public catalog objects use 16-bit sizes, four catalog
slots and at most four banks per object; see
[memory_control.h](../../../src/include/memory_control.h). Raw capacity does not make a
large file one directly addressable object. The largest current file needs at
least 13 banks if retained whole. Its 64,204-byte sample also needs bank-boundary
handling during random/looped access. A 694 KB file exceeds the whole app pool;
that case needs streaming, selective loading or offline conversion.

Start with native app-linked code and shared PCM transport/mixer services;
neither the mixer nor player should depend on BASIC. A first experiment could
mix four voices into 8-bit mono at 8 kHz, then measure quality and both CPU
budgets before choosing a shipping rate. At 10 MHz that rate permits 1,250 CPU
clock cycles per output sample for everything, not just mixing. This arithmetic
is a budget target, not evidence either CPU meets it. Include bank switching,
sample addressing, volume/resampling, FIFO feeding, input/exit and SD stalls.

The emulator already has a PCM model; guest shared audio currently exposes PSG.
Add and test a small PCM FIFO service before claiming a MOD player works. Host
logic tests and emulator audio can validate decoding/mixing; physical FIFO
timing, underruns and audible quality still need focused hardware acceptance.

## CPU architecture, clock and platform considerations

VERA consumes the final PCM stream, not MOD patterns or independent sample
voices. The CPU must interpret rows/effects, advance each voice's sample position
and loop, resample, apply volume and mix the voices before feeding the FIFO.
The [VERA PCM reference](https://github.com/X16Community/x16-docs/blob/master/X16%20Reference%20-%2009%20-%20VERA%20Programmer%27s%20Reference.md)
defines a 4 KiB FIFO, signed PCM formats, stereo/width controls and a playback
rate derived from VERA's clock. Its X16 register addresses are not this board's
host mapping; use the local platform backend and verify installed-core behavior.

| Consideration | Required design or measurement |
| --- | --- |
| CPU speed versus architecture | Equal MHz does not imply equal mixing throughput. Measure actual cycles per generated block on both production compiler backends, including memory/I/O waits. A faster crystal adds CPU budget but does not automatically change VERA's playback rate. Confirm bus timing separately before relying on a clock increase. |
| Arithmetic cost | Sample phase increments, volume scaling and accumulation run for every voice/output sample. Choose bounded fixed-point widths, signed sample handling and lookup tables deliberately; inspect compiler output for expensive multiply/divide or wide-integer helpers. Preserve headroom and saturate the final mix rather than overflowing it. |
| Host I/O | The repo's 6502 backend uses memory-mapped writes; Z80 uses its port-I/O helper. Call overhead, addressing and safe bus-access sequences differ. Measure a block FIFO writer and keep any optimized CPU-specific loop behind one shared interface. |
| Banked sample access | Voices can simultaneously read different samples and cross bank boundaries or loop backward. Account for switching/copying costs and the mapped window's conflict with banked code. Use small flat mixing blocks or measured sample caches, not resident bank-object calls per individual sample. |
| Large-file representation | MOD fields are big-endian, while file offsets and aggregate lengths can exceed 16 bits. Decode explicitly, use sufficiently wide checked offsets, and split bank objects according to existing limits. VERA 16-bit PCM byte ordering must also follow its format, independent of compiler/native endianness. |
| Output quality and bandwidth | Higher rates increase resampling/mixing work. Stereo doubles output bytes relative to mono; 16-bit doubles bytes relative to 8-bit. They change FIFO refill deadlines and copy costs, not just buffer capacity. Choose measured quality levels per platform instead of promising identical high-rate playback. |
| Music clock | Row/effect timing and sample pitch must follow tracker timing and the actual selected PCM rate. Do not derive music speed from CPU busy-loop duration or assume one tracker tick equals one video frame. Recalculate fixed-point stepping for the selected VERA rate. |
| Scheduling and shared resources | Current systems poll rather than use a resident audio IRQ service. Bound mixing, file reads, bank operations and input/graphics work; measure worst-case FIFO service gaps, not only average throughput. SD stalls and graphics compete for CPU/bus time even though PCM has its own FIFO register. |
| Player versus game | A dedicated player can spend more CPU on audio than a game or tracker editor. Reserve a measured budget for input, display and game logic; reduce rate/quality or adopt an offline conversion path if necessary. Keep original MOD playback and converted assets distinct capabilities. |

Keep the format/effect engine and mixer contract shared. Add small architecture-
specific transport or mixing routines only after profiles show a need; do not
fork the whole player per CPU. Emulator cycles and reference output help test
correctness, but physical FIFO deadlines and audible underruns still require
both-board checks. Buffering absorbs temporary stalls; it cannot fix sustained
mixing throughput below the selected output rate.

## Recommended progression

1. Finish the current shared PSG consumer integration separately.
2. Measure a native PCM test tone and bounded four-voice mixer on both CPUs.
3. Use 1979AA as the first end-to-end MOD fixture: tiny data, one pattern, one
   looped sample and only F effects. Then STARWAR for more samples/patterns and
   pattern breaks while staying below a 64 KiB file.
4. Add AIRWOLF for larger banked data/arpeggios, then TAKME for sample offsets,
   slides and larger resources. Compare against reference playback; header
   inspection does not establish the correct timing/effect interpretation.
5. Add the larger corpus example to test streaming feasibility. Tracker editing
   follows a tested reusable player and a deliberate editing/memory contract.

Reproduce the read-only inventory with `scripts/inspect_mod.ps1`. Reports are
written to ignored `output/tests/mod-inspect/inventory.json` and `inventory.csv`.
Originals remain in the [local corpus folder](../../../tests/fixtures/mod/README.md),
outside commits and SD staging. This report records an initial sample set;
rerun the inventory when files are added. Nothing in this assessment changes
the current hardware test list or implements playback.

## Additional local examples, 2026-12-04

Read-only inventory now covers eleven files; originals remain ignored and
unchanged. Seven additions are listed below. This is format/layout evidence,
not validation of audible output or sustainable playback. Reproduce with
scripts/inspect_mod.ps1; complete hashes and sample/effect details are written
to output/tests/mod-inspect/inventory.json and inventory.csv.

| New file | Bytes | Effects observed | Current scope |
| --- | ---: | --- | --- |
| BLADERAV.MOD | 163018 | 0,1,2,3,4,A,C,E,F | 3/4 and the used EA/EB/EE commands implemented; full-song software check; focused hardware checks accepted on both systems |
| KRULL.MOD | 122385 | C,D,F | Both-CPU 30-second software preview passes |
| MACGYVER.MOD | 53310 | C,D,F | Both-CPU 30-second software preview passes |
| RED.MOD | 58815 | C,F | Both-CPU 30-second software preview passes |
| RIGITAL.MOD | 125791 | No nonzero effects | Both-CPU software check reaches natural end before 30 seconds |
| ROCKYTOP.MOD | 40797 | C,D,F | Both-CPU 30-second software preview passes |
| T2.MOD | 50263 | C,D,F | Both-CPU 30-second software preview passes |

Current playback checks are tracked separately in MODPLAY_RESULTS.csv;
a preview does not establish full-song compatibility. BLADERAV uses EA1, EB1,
EB2 and EE5; other E subcommands still fail before playback.

All seven use M.K. signatures and fit the current raw-file capacity. Other
validation and throughput limits still apply. These add no requested hardware
checks to the older TAKME stability fix. Only the current change-specific steps
in MODPLAY.md are requested. Do not publish the supplied songs/excerpts.
