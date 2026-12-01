# FAT Memory-Refactor Regression Checks

Run `make test_fat` from the repository root. This compiles the real FAT read,
lookup, copy, delete and write-common implementations plus the app wrappers with
cc65/sim65 and the production Z80 compiler/z88dk-ticks. All test outputs stay in
`output/tests/fat`; no test code is included in shipped images.

Twelve scenarios use a small in-memory FAT16-style image with two FAT copies:
fragmented multi-cluster data, empty and partial files, nested paths, partitioned
mounts, existing destination and explicit overwrite, disk-full, source-read and
data-write errors, final remount failure, full root directory and legacy lookup.
They check exact bytes, final-sector padding, both FAT copies, chain cleanup,
handle closure, publication/invalidation outcomes and preservation of the source.
Lookup cases cover a boot image in the second root sector and directory-chain
traversal with deleted and LFN entries.

The source-read callback invokes the real FAT byte reader. The disk transport,
OS vector entries and timestamp source are fakes; there is no SD controller or
whole-board emulation. Read failure and remount failure are injected once; cleanup
I/O then succeeds. These checks do not claim rollback after every possible FAT
metadata write failure or physical media loss.

The data-write failure case exposed a pre-existing error-reporting bug: chain
cleanup overwrote `fat_work_status` and the copy could report success. The copy
now saves the original failure before cleanup.

The sequential cursor case compares exact bytes and FAT-sector counts against
the stateless reader, exercises independent cursors, backward reads, EOF/zero
length and read-error retry. OS handles reuse private filename storage for the
cursor after lookup, preserving resident BSS and the public handle ABI.
