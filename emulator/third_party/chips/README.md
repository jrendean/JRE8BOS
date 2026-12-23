# Pinned W65C02S and Z80 cores

Upstream: https://github.com/floooh/chips
Commit: `f2b6715cbfe80bb796f38f96b6f5c248e5c85558`
Commit subject: `fix w65c02 BBRx/BBSx timing`
Imported: 2026-11-23. The W65C02 header retains its original bytes. The Z80
header has a local correction for flags between repeating block iterations.

| File | Upstream path | SHA-256 (original bytes) |
| --- | --- | --- |
| `w65c02.h` | `chips/w65c02.h` | `de958aad423db1112a1b91e3c68c8bf84b299e04036b6840fceb0f99e9d762c5` |
| `z80.h` | `chips/z80.h` | `6ca70ffd91b1bdbaf00f7a41e7092b326145fd1c95dcdd7bb01183370de734f3` |
| `LICENSE` | `LICENSE` | `0c692ece632a8ec6d2a566c9234fdabda655644e6abc70027da9ff7c35e48634` |

License: zlib/libpng; copyright Andre Weissflog. Preserve the header's embedded
notice and [LICENSE](LICENSE) in source distributions; include attribution and
license in emulator packages. Altered versions must be marked. Ordinary builds
use these local files and perform no downloads. Only standard C headers are
required. The generated decoder is included in the header; no generator or
additional upstream runtime files are needed. The header credits MAME for its
decimal arithmetic approach; retain that attribution as well.

Local Z80 SHA-256:
`1f14b75ef2f76ab122eb135995db73a36a6b241fc708edccbf909f5c0ab83c1b`.
The local change updates X/Y from the rewound opcode address and adjusts
H/PV for repeating block I/O. It applies only to the iteration that repeats.
The independently implemented rules use David Banks's
[Z80Decoder findings](https://github.com/hoglet67/Z80Decoder/wiki/Undocumented-Flags),
wiki revision `49e542dd40c36ef7367cb5806292764416dc987a`, as a behavioral
reference. No wiki code or text is imported. The pinned external fixture also
checks the resulting flags. Flag writes additionally track instruction history
for SCF/CCF, including unchanged flag results and prefix clearing. Twelve
POP AF/SCF/CCF cases match the installed CMOS part; other physical history
sequences remain unverified. Snapshot format 3 preserves both history fields.

The upstream header describes cycle-level instruction-vector and Klaus-test
validation. Those complete suites have not been run locally: local evidence is
the adapter's targeted integration fixtures in `tests/test_runtime.c`.

Known limits: each tick is a whole CPU cycle, not PHI2 half phases; no VPB, MLB,
BE or SOB interface is exposed. RDY stalls reads only in this core and uses an
asserted-high software stall bit. Inputs in our wrapper use logical assertions,
not physical voltage levels. Reset is a request handled at an instruction
boundary; its held-low duration and asynchronous behavior are not faithfully
modeled. These require datasheet review and additional implementation/tests
before claiming installed-part accuracy. CPU power-up register initialization
is a deterministic core policy, not a physical chip guarantee.

The Z80 header carries its own 2021 Andre Weissflog zlib notice; retain it in
addition to the repository LICENSE. Its generated decoder is self-contained.
Local integration fixtures in `tests/test_z80.c` cover prefixes, LDIR, DAA,
memory/I/O aliases, MMU, WAIT/HALT, refresh and IM0/1/2/EI/NMI. Independent
full-corpus results are in [VECTOR_TESTS](../../docs/VECTOR_TESTS.md).
The register unions assume a little
endian host; Windows x64 and tested Linux x64 qualify, other host layouts are
unverified. Each tick is a T-state with access strobes, not persistent physical
bus levels. BUSREQ/BUSACK, physical RESET qualification/register preservation,
half phases and exact installed NMOS/CMOS variant behavior remain open. The
adapter holds execution during logical reset and starts at 0000 on release.
