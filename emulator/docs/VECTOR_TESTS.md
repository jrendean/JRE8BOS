# External instruction fixtures

The test-only `jre8emu_vectors` shared library compiles the production adapters
unchanged in separate translation units. Its seeding functions set architectural
registers and a pending fetch without adding a runtime debugger/CPU ABI. These
tests supplement the independent public-adapter arithmetic/control fixtures;
they do not replace reset, interrupt, scheduler or board tests.

| Dataset | Author / pinned upstream revision | License / local changes |
| --- | --- | --- |
| [65x02, wdc65c02/v1](https://github.com/SingleStepTests/65x02/tree/2f6980a2d95757486c7bee24355c360e40e2a224/wdc65c02/v1) | Thomas Harte et al.; `2f6980a2d95757486c7bee24355c360e40e2a224` | MIT; retained `tests/vectors/6502-LICENSE`. Offline smoke data selects the first two cases from each nonempty opcode file, combines JSON and gzip-compresses it; expectations are unchanged. |
| [Z80 v1](https://github.com/SingleStepTests/z80/tree/ebe1875d48f374bcfd4b505d8eb8ee751568b5f7/v1) | SingleStepTests contributors; `ebe1875d48f374bcfd4b505d8eb8ee751568b5f7` | MIT; retained `tests/vectors/z80-LICENSE`. Offline smoke data selects the first two cases of the 47 files listed below, combines JSON and gzip-compresses it; expectations are unchanged. |

Local consumers: `tests/vector_6502.c`, `vector_z80.c`, `run_vectors.py`,
`fetch_vectors.py`, compressed smoke data and CMake test registration. No
upstream generator or implementation is imported. Both licenses accompany the
test data; the test bridge/data are excluded from installed runtime packages.

Offline CTest runs 508 WDC cases covering all 254 supplied nonempty opcode
files and 94 representative Z80 cases. Z80 files are `00 01 06 10 18 21 32 34
3e 76 80 87 90 a0 af c3 c5 c9 d3 db`, `dd 21`, `dd 36`, `dd cb __ 06`,
`ed 44`, `ed 4d`, `ed 57`, `ed 67`, `ed a0`, `fd 21`, `fd cb __ c6`,
`cb 00`, `cb 46`, `cb 86`, and `ed b0/b1/b2/b3/b8/b9/ba/bb` (one file each).
SCF/CCF files `37`, `3f`, `dd 37`, `dd 3f`, `fd 37`, `fd 3f` are also included.
This small CI selection covers ordinary, CB, DD,
ED, FD and indexed-CB forms, memory, stack and port transactions. It is not the
full external corpus.

Full acceptance run, 2026-12-22, Linux GCC:

- WDC: all 2,540,000 supplied cases pass final registers, memory and every
  address/data/read/write bus cycle plus instruction duration. Upstream `cb`
  (WAI) and `db` (STP) files are empty; local runtime/control tests cover those
  operations separately. This does not establish physical timing or interrupts.
- Z80: all 1,604,000 supplied cases are exercised. After accounting for the
  core's repeated HALT fetch versus the fixture's post-HALT architectural PC,
  all 1,604,000 pass. The repeat-block correction closed 6,682 discrepancies;
  Q seeding and flag-history tracking close the remaining 2,210 SCF/CCF cases.

Z80 comparisons include main/shadow registers, WZ, I/R, interrupt mode/enables,
final memory, supplied port transactions and total T states. They exclude
final hidden `q`, `p` and `ei` fields, exact bus-strobe
sampling, reset/interrupt inputs and analog behavior. The upstream corpus uses
an NMOS-derived Ares implementation with simplified strobes. The installed
Z84C00 is CMOS. Initial Q is now seeded, and the installed Z84C0010PEG independently
confirms the twelve POP AF followed by SCF/CCF cases below. Full physical Z80
conformance remains unverified.

Physical flag check, 2026-12-22: a 149-byte RAM diagnostic was loaded through
`DEBUG LOADHEX`, run at `$6000`, and its 24 result bytes read at `$6200`.
No SD files were changed. Each case starts with A=0 and F=`28` or `29` via
POP AF, then executes SCF or CCF with no prefix, DD or FD. All six SCF results
are `29`; each CCF pair is `29 38`. A remains zero. The production adapter
matches every byte; `test_z80.c` retains these independently observed cases.
The serial recording and upload generator are under
`output/experiments/z80-flags/`. This tests flag history after POP, not every
instruction's silicon history or electrical bus timing.

Fetch to ignored output explicitly; ordinary CTest never accesses the network:

```sh
python3 emulator/tests/fetch_vectors.py 6502 output/experiments/cpu-vectors
python3 emulator/tests/fetch_vectors.py z80 output/experiments/cpu-vectors
python3 emulator/tests/run_vectors.py <build>/libjre8emu_vectors.so \
  output/experiments/cpu-vectors/6502/2f6980a2d95757486c7bee24355c360e40e2a224/*.json
python3 emulator/tests/run_vectors.py --machine z80 --report output/z80-vectors.json \
  <build>/libjre8emu_vectors.so \
  output/experiments/cpu-vectors/z80/ebe1875d48f374bcfd4b505d8eb8ee751568b5f7/*.json
```

Windows uses `jre8emu_vectors.dll` and a Python interpreter of the same bitness.
Fetching checks the pinned Git tree/blob identities and complete JSON before
publishing cache files. Existing mismatched cache files are fetched again.
The two corpora together consume several GB and are optional local inputs.
`--report` records per-file counts and first discrepancies, returning failure
if any differ. Evidence is under `output/logs/emulator-finish/vectors-*` and
`output/experiments/emulator-vectors/z80-full-report.json`.
