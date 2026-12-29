# BASIC loading and overlay-transfer batch

2026-12-06, baseline `a358a8d`. All implementation and automatic checks are
complete. **CACHECHK.BAS passed on both physical boards by user report, 2026-12-06.**
This batches the next performance work; deferred language/storage features are
unchanged. No ROM, OS ABI, ATtiny firmware, assembly or CPU model changes.

## Changes and invariants

1. Shared CRC-16/CCITT-FALSE uses an algebraic byte fold instead of a nibble
   lookup table. Initial value FFFF, polynomial 1021, header/payload coverage,
   exact EOF and stored checksum bytes remain unchanged. It saves 76/65 bytes
   in BASIC's CRC-only frontend experiment, and 81/65 bytes in each VI/GAMECFG
   frontend (6502/Z80). All consumers use the same helper, not private algorithms.
2. BASIC restores only the overwritten engine prefix when its RAM cache is valid.
   The build puts cc65's mutable jump-vector DATA before CODE/RODATA; it rejects
   a non-prefix DATA segment or a Z80 engine with initialized DATA until its
   prefix is defined. Mutable DATA must fit the first 256 bytes, always restored.
   Every intervening module raises a page-rounded high-water mark through its
   payload **and BSS**. Rounding conservatively restores up to 255 extra bytes.
   The remaining suffix is immutable CODE/RODATA, not retained mutable state.
3. Unpinned FWRITE loads invalidate the whole engine extent. Invalid cache state
   always forces a full checked load; a failed prefix read falls back to it.
   A failed cache store cannot authorize reuse. BSS is cleared on every cached
   entry, and source/edit invalidation and file/memory shared-slot ownership remain.
   No new banks, catalog slots or reduced source/string/input buffers are used.
4. BASIC's private format advances to **17** to enforce the layout contract.
   Deploy all nine matching BASIC files together. VI and FWRITE retain format 12;
   no language/context feature or public ABI is added. Generic SDK loaders keep
   full validation and do not acquire BASIC's suffix assumptions.

A byte-exact watermark experiment exceeded the 6502 fixed frontend gate. The
retained page watermark uses one byte and existing descriptor space; the original
limits were kept. This is a measured copy reduction, not compression or a new
interpreter. Native games continue to call shared services directly.

## Results and memory costs

Paired end-to-end emulator RUN measurements at simulated 10 MHz:

| Workload | 6502 improvement | Z80 improvement |
| --- | --- | --- |
| Scalar cold / warm | 11.54% / 8.51% | 12.35% / 7.82% |
| Numeric array cold / warm | 11.01% / 7.46% | 12.10% / 7.84% |
| String mutation cold / warm | 7.06% / 3.67% | 8.52% / 3.21% |
| LEN preparation cold / warm | 8.48% / 4.95% | 9.51% / 4.96% |
| Three immediate PRINTs | 12.23% | 10.67% |

Cold means module-cache misses within the measured command, not a whole-system
cold boot. All warm commands retain zero SD reads. These are workload-specific
emulator gains; no physical timing claim is made. [All 18 rows](TRANSFER_BATCH_PROFILE.csv)
retain before/after cycles and SD reads. The exact accepted baseline packages and
resident/emulator code were unchanged, so their prior profile was reused rather
than repeated. CRC-only, combined and final invariant-checked profiles use the
existing host trace hook; production contains no profiling instrumentation.

| Bytes / reserve | 6502 before -> after | Z80 before -> after |
| --- | --- | --- |
| BASIC.COM payload | 4723 -> 4737 | 4198 -> 4246 |
| Fixed frontend BSS | 56 -> 58 | 415 -> 416 |
| Fixed frontend free space | 85 -> 69 | 251 -> 202 |
| Engine payload including header | 15036 -> 15036 | 12875 -> 12875 |
| VI.COM | 3435 -> 3354 | 2558 -> 2493 |
| GAMECFG.COM | 4640 -> 4559 | 3301 -> 3236 |

BASIC spends 14/48 code bytes and 2/1 static bytes to reduce copying; the two
shared-loader consumers recover more space, for 148/82 fewer total deployed code
bytes across those apps. Engine capacity and reserved stack stay unchanged.
Frontends remain tight; a size-gate pass does not imply room for arbitrary features.
[Package/consumer hashes](TRANSFER_BATCH_MANIFEST.csv) identify the matching files.

## Automatic evidence and execution budget

[Results](TRANSFER_BATCH_RESULTS.csv) distinguish completed automatic checks from
accepted physical checks. Local logs are under `output/logs/basic-transfer-*`.

- Reuse `tests/basic/crc.inc`'s independent bit-serial oracle in the core fixture
  and a small standalone compiler test: known 29B1 vector, all byte values with
  six seeds and a 32K rolling stream. No copy of the optimized recurrence is
  used as the oracle. Both compilers pass.
- Production `load_module` policy runs against independent overwrite/bank fakes:
  all six other roles, BSS-tail rounding, maximum across multiple replacements,
  mandatory mutable prefix, full invalidation, failed reads/cache publication
  and BSS reset. Both compilers pass. The existing fixture runner accepts an
  explicit Z80 code location so this test owns $4200-$5200 without overwriting
  its own code. Existing loss-order/input fixtures still pass.
- Overlay reader tests pass both compilers: aligned reads, tails/guards, read
  errors, CRC corruption, wrong identity/layout/version and capture checkpoints.
  cc65 compilation now uses the existing contained-object helper too.
- Real guest cases pass both CPUs: ordinary edit/SAVE/LOAD, repeated cached file
  launches, sequential file channels, sprites, 600 sustained input reports,
  corrupt writer and old engine rejection. Shared CRC consumers also pass VI
  normal edit/save/quit and GAMECFG persistence/inheritance/writer-failure checks.
- The new combined file passes twice per CPU, including a bare cached COM launch.
  Trace checks reject writes into retained engine CODE/RODATA outside loader/
  cache-copy scopes, excluding mapped bank data. Profiling now recognizes BASICFIL
  and identifies the moved mutable prefix correctly; these were host-harness
  gaps exposed by the combined case, not relaxed guest checks.
- Sampled stacks in that case pass: 6502 uses 227 software-stack bytes, leaving
  285 reserved bytes; Z80 leaves at least 335 bytes above its boundary. Samples
  are not a worst-case proof. Normal production memory/placement gates pass.

Only affected fixtures and consumers ran; no full BASIC release, long MOD corpus,
new emulator or repeated hardware checklist. Diagnostics remain test-side.

For reproduction, build BASIC with `scripts/build/build_basic.ps1` for each CPU;
shared consumers use existing VI/GAMECFG scripts. Build the host guest harness
through `Build-HostGuestHarness`, then run `scripts/performance/profile_basic.ps1 -Warm`
with matching roots. `tests/basic/smoke.ps1 -Case cache-check` selects the combined
case; `scripts/test/test_basic.ps1` records focused module-fixture arguments. The CRC
fixture is registered in `scripts/test/test_control.ps1`. Run those selected fixtures
while iterating rather than using the full suites by default.

## Accepted hardware round (historical)

The following procedure passed on both boards. It is historical evidence, not a recurring request. Refresh `output/sd/<cpu>` when reproducing it, including all matching BASIC modules
and the new example. The shared-loader VI/GAMECFG frontends are staged too.
**No ROM or ATtiny flash.** On each board run once:

```text
BASIC BASIC/TESTS/CACHECHK.BAS
```

No typing, mouse/controller action or audio check is needed. Expect:

```text
PASS: LANGUAGE AND FILE CACHE
PASS: DEVICE AND GRAPHICS CACHE
CACHE CHECK COMPLETE
```

A short graphics display occurs between the first and second PASS, then text and
the shell return. Report any FAIL/error or missing completion. This replaces
other manual checks for this batch; do not repeat ATOMCHK or old release suites.
Acceptance is complete; this report and its CSVs are archived together. No further hardware check remains for this batch.
