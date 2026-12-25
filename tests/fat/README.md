# FAT Memory-Refactor Regression Checks

Run `make test_fat` from the repository root. This compiles the real FAT read,
lookup, copy, delete, rename, rmdir and write-common implementations plus the app wrappers with
cc65/sim65 and the production Z80 compiler/z88dk-ticks. All test outputs stay in
`output/tests/fat`; no test code is included in shipped images.

Thirty scenarios use a small in-memory FAT16-style image with two FAT copies.
The original twelve cover:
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

Ten write/replace cases and four streaming cases cover normal, empty, nested,
read-only, full-disk and source/data/directory I/O error paths. The final three
mutation cases reuse this fixture through `mutation.inc`: late-slot delete,
rename and rmdir with permission denials, conflicts, non-empty directories,
reload/publication failures, metadata and neighboring-entry preservation, and
both FAT copies. They pass against both the original and refactored mutation
implementations. See [the bounded reuse report](../../docs/completed/audit/FAT_MUTATION_REUSE.md).

The current runner has 51 base scenarios (0 through 50), 20 write/cancellation
service scenarios (51 through 70), a separate root/label fixture, and read-only
mount scenario 71 compiled for both resident and ROM profiles on both compilers.
Run the latter alone with `scripts/test/test_fat.ps1 -MountProfile resident` or
`-MountProfile rom`. Those builds reuse the decoded BPB sector as FAT workspace;
they do not include app-copy/label buffer lifetimes in their active scenario.
Mount checks cover reads/iteration, remount, partition fallback, bad signatures
and ROM boot sector-list limits. Ordinary COPY and LABEL keep independent
storage. `append.inc` covers retained-tail reuse and failed
publication/retry. `format.inc` covers corrupt BPBs, geometry/chain bounds,
partition fallback and rejection of a FAT12 partition: this driver uses FAT16
links. Read/write faults are controlled injections, not power-loss atomicity.
Full FAT execution is appropriate when shared geometry or mutation code changes;
unrelated frontend/documentation changes use their focused fixtures instead.
