# BASIC integer math helpers

Implemented 2026-12-02 with code-space recovery against bdb6ee3. Automated checks pass and the user confirms MATHCHK.BAS passes on both physical systems (2026-12-02).
This is the first of the two requested commits. Scrolling/sprite work follows.

ABS, SGN and MOD(a,b) are checked numeric functions. MOD has the dividend's
sign; divisor zero errors, and MOD(-32768,-1) is zero. RANDOMIZE seed and
RND(limit) provide repeatable bounded game/example values, with zero seed
mapped to one. There is no new infix MOD spelling or real-number arithmetic.
See the [reference](../BASIC_REFERENCE.md#integer-math-and-seeded-random-numbers).

RND results reuse prepared numbers in the working line, avoiding duplicate
stream advances during string sizing/reparsing. Stored/saved source is unchanged.
The generator is shared app-linked C usable directly by native games.

## Memory and compiler behavior

BASIC private format is now 16 because the context adds a two-byte seed.
FWRITE/VI remain 12; resident OS ABI remains 002E. No extra banks/catalog
slots were added. All matching BASIC package files must be installed together.
Parser/loader checks are shared, bounded string lengths use byte temporaries,
and cc65 register variables retain context pointers in selected shared routines.
Code-space-only measurements from the preceding pass are archived in
[SESSION_SPACE](SESSION_SPACE.md); those hashes describe that snapshot.

Z80 needs explicit dividend-sign remainder handling and unsigned string-byte
comparison to retain the same behavior as 6502/native fixtures. These small
backend differences are covered by guest tests; no new assembly was added.

## Automated checks

The 14 sim65 language fixtures pass, including boundaries/errors and random
reparse/reseed checks. Native MSVC core checks pass. The shared generator tests
all 65535 nonzero states and zero-seed normalization with sim65 and MSVC.
Both production compilers' media/overlay-reader fixtures pass.

Focused guest checks cover math, functions, unsigned/binary strings, stack,
read channels, load/save/editing, sprites, graphical PRINT and previous-version
rejection. Both memory gates pass; staged SD folders and images are refreshed.
See [results](MATH_HELPERS_RESULTS.csv), [hashes](MATH_HELPERS_MANIFEST.csv) and
[bounded emulator profiles](MATH_HELPERS_PROFILE.csv). Existing warm workloads
retain zero SD reads; this feature addition is not a universal speedup claim.

## Accepted hardware scenario per CPU

Both systems passed this scenario by user report (2026-12-02). The procedure is retained for reference, not as a recurring test request.

Update the nine matching BASIC package files in OS from output/sd/<cpu>, plus
BASIC/TESTS/MATHCHK.BAS. No ROM, OS or ATtiny update is needed. Run:

```text
BASIC BASIC/TESTS/MATHCHK.BAS
```

No interaction is needed. Expect PASS: ABS, SGN AND SIGNED MOD,
PASS: SEEDED RANDOM AND STRING REPARSE, then MATH CHECK COMPLETE and the prompt.
No FAIL or BASIC error should appear. No prior hardware script needs repeating.
