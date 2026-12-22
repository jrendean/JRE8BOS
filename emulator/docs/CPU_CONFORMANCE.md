# Bounded CPU arithmetic conformance

Accepted 2026-12-22. `tests/test_cpu_arithmetic.c` executes 1,350,720 independently
calculated vectors through the public CPU bus adapters. No upstream CPU types,
arithmetic helpers, generated expectations or private register writes are used.
Tiny instruction programs establish operands and carry, perform one operation,
then reach STP/HALT. A 128-tick guard catches failure to finish; it does not
assert a physical instruction duration. Memory reads use a test-only flat bus;
the existing board/runner tests cover decode and peripheral integration.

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

Next coverage: documented addressing modes and 16-bit/prefix/rotate behavior,
then separately pinned independent full instruction vectors and physical bus
traces for the installed boards. No production CPU/device code, clocks, guest
binaries or shipped interrupt wiring changed in this batch.
