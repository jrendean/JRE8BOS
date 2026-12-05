# Resource EOF with exhausted RAM banks

2026-12-05, baseline `dc63f6f`. Follow-up to A24 in the
[shared media audit](SHARED_MEDIA_AUDIT.md#a24-constrained-memory-eof-follow-up).
Implemented and automatically validated on both current CPUs. This closes A24,
not the repository-wide audit.

## Failure and shared fix

The unsized resource loader allocates a bank before reading. With no spare bank,
empty files and EOF exactly at 16/32/48 KiB incorrectly failed with a bank error,
even when the payload itself fit. All four cases fail against the old loader
in the regression fixture.

After `MEMORY_BANK_NO_FREE`, the loader now probes one byte through the existing
OS file-read service. Zero bytes confirms EOF without an extra bank. A data byte
means the payload does not fit, so loading still fails and releases partial
banks; read errors remain file errors. Other allocation errors do not trigger
the probe. The failed allocation's fixed output byte is safe scratch: `banks[]`
already owns every allocated bank ID. No additional workspace is introduced.

The ordinary successful allocation/read path is retained. No file-size/peek API,
private FAT walk, raw bank mapping, assembly or ABI extension is needed. Internal
stream callers must abandon/close the stream on error: a capacity failure can
consume one probe byte. Both public single-file and segmented adapters already
close the stream and preserve their documented failure ownership.

`app_resource_file.c` now applies BANKDATA pragmas only to cc65 guest app builds,
matching `app_resource.c`. This lets ordinary sim65 fixtures link the production
loader; guest placement remains unchanged.

## Regressions and real guest validation

`tests/control/resource_eof_test.c` uses an independent forward-only file and
finite bank/catalog model. It checks exact-fit empty/16/32/48 KiB loads, a spare
bank, one-byte-too-large input, short reads, file/bank errors, cancellation,
catalog failure that clobbers its output ID, cleanup, the 65,535-byte limit,
segmented exact boundaries, and maximum four-segment success/oversize rejection.
Both compiler targets pass through the existing portable fixture runner.

`scripts/test_resource.ps1` owns the common recipe used by the control and MOD
suites. Existing shared-control fixtures also pass.

The focused `scripts/test_mod.ps1 -Guest -EofOnly` test occupies 23 of the 24 app
banks, then plays a valid 16 KiB `BANKFIT.MOD` with the single remaining bank.
It reuses the original probe audio, declaring silent padding as an unused sample
instead of weakening the MOD parser's trailer checks. The existing `EXACT.MOD`
fixture remains unchanged. Natural completion and Ctrl-C runs check PCM output,
display/PSG/MMU cleanup, release of the payload bank and preservation/release of
the fixture's raw banks. Both existing emulated boards pass without device changes:

| CPU | Natural PCM bytes | PCM hash | FIFO-empty observations |
| --- | ---: | --- | ---: |
| 6502 | 285644 | `843416E5` | 0 |
| Z80 | 131834 | `9CA6C8B9` | 0 |

These match the established probe oracle at the existing stereo rates. Playback
quality/rate and mixer code are unchanged; this is loader reliability work.

## Fresh build cost and staging

Same production toolchains/flags and complete native MODPLAY builds:

| CPU | MODPLAY.COM before → after | Increase | BSS |
| --- | ---: | ---: | ---: |
| 6502 | 19293 → 19399 | 106 | 469 unchanged |
| Z80 | 18685 → 18941 | 256 | 471 unchanged |

6502 BANKDATA remains 1979 bytes at `$2D3E..$34F8`; fixed loader/cache data do not
grow. Z80 song/cache placement stays unchanged; gain-map alignment padding grows
from 18 to 205 bytes, accounting for 187 bytes of its image increase. Preserve
that measured cost rather than presenting this as a size optimization. Both
platform memory gates pass; no new stack buffer is used.

Only `UTILS/MODPLAY.COM` changes in each staged SD tree. The
[manifest](RESOURCE_EOF_MANIFEST.csv) records sizes and SHA256. Matching normal
outputs/maps and managed emulator images are refreshed. ROM, SYSTEM, ATtiny,
BASIC, VI and game binaries are unchanged. No mandatory hardware repeat remains
after the compiler, resident-service guest and PCM checks; no new physical
acceptance or hardware timing measurement is claimed.

Reproduce from the repository root:

```powershell
scripts/test_resource.ps1
scripts/test_control.ps1
make -o system_6502 -o system_z80 app_6502_MODPLAY app_z80_MODPLAY
scripts/test_mod.ps1 -Guest -EofOnly
scripts/validate_memory.ps1
```

Baselines/candidates are under `output/experiments/resource-eof/{before,after}`;
logs use `output/logs/resource-eof-*`. Test disk images stay under `output/tests`.
No external implementation is imported. Remaining app/SDK, FAT read-only/
insertion, emulator/tooling and logic review stays open in the audit ledger.
