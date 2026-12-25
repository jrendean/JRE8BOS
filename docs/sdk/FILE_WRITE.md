# App-linked file-write services

`src/apps/common/app_fat_write.h` declares the shared mutation adapters. Their
FAT state belongs to the app; resident read handles use separate workspace.
These synchronous services are non-reentrant and retain the current 8.3 path
and 65535-byte write limits. There is no new resident write-handle ABI or BASIC
language binding in this batch. Batch files and shell pipes remain deferred.

| Service | Contract |
| --- | --- |
| `app_fat_write_file_replace` | Create or replace with supplied bytes; publish a new chain before releasing the old one |
| `app_fat_write_file_source` | FAT_FILE_STREAM profile; exact sequential callback chunks of at most 512 bytes |
| `app_fat_append_file` | Existing append contract, including create-if-missing and bounded tail handling |
| `app_fat_copy_file` | Resident source handle, optional replacement and cancellation; rejects replacement of the source's directory slot |
| `app_fat_write_file_at` | Optional `app_fat_file_range.c` with FAT_FILE_STREAM writer; existing file only, preserve prefix/suffix and allow extension through EOF |

Write-at rejects directories, protected files, offsets beyond EOF and results
over 65535 bytes. A valid zero-length operation is a no-op without opening a
handle. Data must be a valid non-null buffer for the requested length. The
original file remains readable through its resident handle until publication;
all handles close on success, error or cancellation. Extension bytes come from
the patch; sparse holes are not supported. This service replaces the chain,
rather than modifying the old sectors in place.

Source callbacks must not reenter the app-local FAT stack. They can return
`FAT_ERR_CANCELLED` (appended to the status enum, preserving existing values).
Write-at accepts a non-FAT cancellation callback before each source chunk.
COPY/MOVE check before each read and immediately before publication. A late
request after publication cannot roll back a committed file. MOVE never polls
between committing the destination and deleting the source.

New chains are released on pre-publication failure. Errors survive cleanup;
media-info caches are invalidated even when an error may follow a mutation.
FAT has no journal: power loss, torn writes or cleanup I/O errors can leave
inconsistent metadata or orphan clusters. A cleanup error after publication
can report failure even though the destination has changed; MOVE retains its
source in that case. No crash-consistency claim is made.

Entry location/update helpers live in `fat_file_entry.c` so copy consumers do
not acquire the full replacement writer. Existing Make source groups select
the appropriate optional units. Range users select `APP_FAT_RANGE_SRCS` and
`FAT_FILE_STREAM`; that group excludes append and unused adapters so a range-only
consumer does not acquire their code. Its budget must be checked with the
consumer's own frontend, buffers and stack. Register a new consumer with the
existing FAT timestamp CPU-source selection (`APP_FAT_TIMESTAMP_APPS`) and the
usual platform/SD backend selections, just as for the current mutation apps.

Targeted verification: `scripts/test/test_fat.ps1 -Services` exercises real disk bytes,
both FAT copies, sector-boundary cancellations, replacement failures, self-copy,
write-at preservation/extension/bounds and handle cleanup on both compilers.
`scripts/test/test_file_control.ps1` independently checks COPY/MOVE frontend ordering.
The default FAT test includes these service cases at final full-suite acceptance.

The SD receiver additionally selects `FAT_FILE_STREAM_NEW` for the optional
`fat_write_file_new_source_path` create-only counterpart. It rejects an
existing destination before allocating/receiving its chain. Existing stream
consumers keep their original linked code. [Upload contract](../tools/SD_UPLOAD.md).
