# Bounded CPU conformance

[External vectors](VECTOR_TESTS.md) additionally exercise the full supplied
WDC corpus (2,540,000 passes) and Z80 corpus (remaining discrepancies recorded).
Those test-only bridges use private architectural seeding; the independently
authored public-adapter fixtures described below remain unchanged.

Accepted 2026-12-22. `tests/test_cpu_arithmetic.c` executes 1,350,720 independently
calculated vectors through the public CPU bus adapters. No upstream CPU types,
arithmetic helpers, generated expectations or private register writes are used.
Tiny instruction programs establish operands and carry, perform one operation,
then reach STP/HALT. The shared `tests/cpu_fixture.h` driver now limits programs
to 256 ticks; that guard does not assert a physical instruction duration.
Memory uses a test-only flat bus; the existing board/runner tests cover decode
and peripheral integration. The arithmetic consumer rejects all writes.

| CPU / operations | Input space | Checks |
| --- | --- | --- |
| 65C02 binary ADC/SBC | All 256 x 256 operand pairs and both input carries, 262,144 vectors | Accumulator, C/N/Z/V and unchanged binary D mode |
| 65C02 decimal ADC/SBC | All valid 00..99 packed-BCD pairs and both input carries, 40,000 vectors | Decimal result modulo 100, carry/no-borrow, N/Z and D mode |
| Z80 immediate ADD/ADC/SUB/SBC/CP/AND/XOR/OR | All 256 x 256 operand pairs and both input carries, 1,048,576 vectors | Accumulator (preserved for CP), documented S/Z/H/PV/N/C flags; carry ignored where required |

The binary oracle uses signed integer ranges for overflow and unsigned ranges
for carry. Z80 half-carry/borrow uses the low-nibble integer range; logical
parity counts set bits. The decimal oracle converts decimal operands to packed
BCD and compares against integer arithmetic modulo 100. It deliberately does
not check decimal V, invalid BCD digits, Z80 undocumented flag bits 3/5, DAA,
other operand/addressing forms or other instruction families. These exclusions
are coverage gaps, not statements that the corresponding hardware behavior is
undefined. Exhausting this bounded input space is not full CPU conformance.

Behavioral references, not imported code or vectors:

- The Western Design Center, **W65C02S datasheet**, April 8, 2022, sections 2.3,
  2.6 and operation/status tables:
  https://www.westerndesigncenter.com/wdc/documentation/w65c02s.pdf
- Zilog, **Z80 CPU User Manual**, UM008011-0816, August 2016, status flags and
  8-bit arithmetic/logical instruction descriptions:
  https://www.zilog.com/docs/z80/um0080.pdf

Only documented instruction/flag semantics inform these independently authored
tests; no vendor implementation, test dataset, prose or license text is copied.
The publication terms of these documents are not assigned to project code.

Reproduce with `./emulator/build.ps1 -Test` on Windows, or configure/build the
portable CMake project and run `ctest --test-dir <build> -R cpu_arithmetic -V`.
Both Linux CI compiler jobs and the Windows package build execute the fixture.
Native MSVC, Linux GCC and Clang logs are under
`output/logs/emulator-conformance/`. All existing emulator tests stay required.

## Addressing, word arithmetic and rotate acceptance

Also accepted 2026-12-22: `tests/test_cpu_modes.c` adds 603,861 vectors, bringing
the two conformance fixtures to **1,954,581** cases. The shared header handles
bus transport only; expectations remain outside the production implementation.
All register/flag setup runs as instructions, including POP AF for Z80 flag
seeds. Memory-capable programs verify write count and destination as well as
results; read-only cases still reject any write.

| Coverage | Vectors | Boundary and preservation checks |
| --- | --- | --- |
| 65C02 LDA/STA, eight memory forms | 164,352 | All byte data, selected zero-page/pointer/index/page/16-bit wrap boundaries; X and Y are distinct; load/store flags and index preservation |
| 65C02 JMP indirect and indexed indirect | 21 | Page-end high-byte fetch and 16-bit pointer wrap; incorrect NMOS-style high-byte location leads to a distinct result |
| 65C02 ASL/LSR/ROL/ROR | 30,720 | All byte values and both carries, accumulator/zero-page/zero-page-X/absolute/absolute-X; C/N/Z, preserved V/D, one memory write |
| Z80 ADD HL/IX/IY and ADC/SBC HL | 192,640 | Four documented source pairs across 14 boundary words and all 64 documented input-flag combinations; sign/zero/half-carry/overflow/borrow and unaffected register/flag checks |
| Z80 RLCA/RRCA/RLA/RRA | 65,536 | All byte values and all 64 documented input-flag combinations; preserved S/Z/PV, cleared H/N |
| Z80 CB RLC/RRC/RL/RR/SLA/SRA/SRL | 28,672 | All byte values, both carries and eight register/(HL) selectors; documented flags, unchanged other registers, one write for (HL) |
| Z80 DD/FD indexed A loads/stores and documented CB memory rotates/shifts | 121,920 | All signed displacement bytes at three boundary bases and five data values; address wrap, distinct IX/IY and unchanged BC/DE/HL/SP, documented flags and one destination write |

The addressing fixture omits cases where data overlaps its own pointer or BIT
flag seed. Z80 low addresses 0000..0002 hold the reset jump and are skipped as
indexed data destinations; each displacement remains covered at another base.
Word arithmetic uses a boundary grid, not every pair of 16-bit operands. Z80
CB/indexed cases use 00/D7 flag seeds; word arithmetic and accumulator rotates
cover all 64 documented flag combinations. Undocumented
SLL and indexed-CB register-copy forms and bits 3/5 remain excluded. LDX/LDY
addressing, relative branches, stack/control flow, bit operations, DAA and the
remaining instruction families still need broader independent coverage.

Behavioral references are the same WDC/Zilog revisions above, now also covering
addressing, word arithmetic and rotate/shift instruction tables. Zilog's manual
was also consulted through its [HTML mirror](https://zany80.github.io/documentation/Z80/UserManual.html),
which identifies UM008011-0816, August 2016. The mirror is a specification
reference only; no implementation, vector data or publication text is imported.

Run `ctest --test-dir <build> -R 'cpu_arithmetic|cpu_modes' -V` for this bounded
gate. Native MSVC and Linux GCC/Clang each pass all 15 locally available CTest
cases, including both conformance fixtures. Current logs are under
`output/logs/emulator-modes/`; CI will execute the same new test on its next run.
No production CPU/device code, clocks, guest binaries or shipped IRQ wiring
changed. Next coverage is relative branches, stack/control flow and bit
operations, followed by separately pinned full instruction vectors and
physical bus traces. These fixtures do not establish full CPU or timing parity.

## Relative, stack/control and bit acceptance

`tests/test_cpu_control.c` adds 4,182,720 independently generated cases on
2026-12-22, bringing bounded conformance to **6,137,301** cases. It covers:

| Coverage | Cases |
| --- | --- |
| 65C02 conditional branches/BRA, all displacement bytes and status combinations at selected page/wrap boundaries | 582,912 |
| 65C02 PHA/PLA, PHX/PLX, PHY/PLY, PHP/PLP, nested JSR/RTS and BRK/RTI, including all 256 stack positions | 229,632 |
| 65C02 RMB/SMB with all byte/status inputs; zero-page/absolute TSB/TRB with all byte pairs and two flag seeds | 786,432 |
| 65C02 BBR/BBS, all bit positions/displacements at selected origins with set/clear/complement data | 128,768 |
| Z80 JR conditions/DJNZ, all documented flag combinations and displacement bytes at selected origins/counters | 581,760 |
| Z80 PUSH/POP BC/DE/HL/AF/IX/IY, all 65,536 words at four stack boundaries | 1,572,864 |
| Z80 conditional/unconditional CALL/RET and all RST vectors at four stack boundaries and all documented flags | 6,592 |
| Z80 CB BIT/RES/SET, all bit/value/register or (HL) selectors and both carries with varied flag seeds | 98,304 |
| Z80 DD/FD indexed BIT/RES/SET, all bit/displacement bytes with selected bases/data and varied flags | 195,456 |

Checks include flag/register preservation, return destinations, stack byte
order, stack-pointer wrap, memory mutation and write counts. Cases where a
landing or stack write would overwrite fixture setup/reset instructions or
the operand under test are explicitly excluded. Every displacement/bit remains
covered elsewhere. The observer ignores the final SYNC value as STP/HALT takes
effect; it records completed instruction fetches before the stopped state,
without asserting physical bus phases or instruction timings.

MSVC, GCC and Clang each pass 16 local CTest cases. Logs are under
`output/logs/emulator-finish/control-*.log`. No production CPU or guest code
changed. These additions do not replace pinned external full-instruction
vectors, variant-specific undefined behavior research, or physical captures.

## Physical decimal arithmetic comparison, 2026-12-22

A 202-byte RAM diagnostic at `$6000` preserves A/X/Y/P, exercises twelve
valid-BCD ADC/SBC cases and writes A plus P masked with `$CB` at `$6200`.
The mask retains N/V/D/Z/C. `DEBUG LOADHEX`, `DEBUG RUN $6000` and
`DEBUG DUMP $6200 24` require no SD update. The installed W65C02S and the
production adapter both returned these result/flag pairs:

```text
00 0A  10 08  00 0B  00 4B  00 0B  80 C8
00 0B  99 88  99 88  79 49  00 0B  08 09
```

The first six are ADC and the rest SBC. Exact operands, carry inputs and
observed expectations are retained in `test_cpu_arithmetic.c`. This adds
physical decimal overflow checks without deriving V from binary arithmetic.
It does not establish physical instruction duration, reset or invalid BCD.
Logs: `output/logs/emulator-physical/20261222-decimal/`; upload generator and
raw diagnostic: `output/experiments/6502-decimal/`. Both ports were closed
and both boards remain at their shell prompts after the RAM-only diagnostics.
