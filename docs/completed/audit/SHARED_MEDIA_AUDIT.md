# Shared media/resource audit and VI/BASIC commit boundary

2026-12-05, against `69245d7` plus the documented VI/parser/input candidate.
This closes the bounded review for the current commit, not the repository-wide
audit. Exact implementation changes, costs and manifests remain in the
[VI](VI_CODE_AUDIT.md), [BASIC parser](../../basic/PARSER_CODE_AUDIT.md) and
[BASIC input](../../basic/INPUT_CODE_AUDIT.md) reports.

## Reviewed paths and decisions

Reviewed `app_sprite_load.c/.h`, `app_sprite_visibility.c`,
`basic/basic_sprite.c` and the `basic_file.c` sprite-load consumer;
`app_vera_assets.c`, `app_vera_transfer.c`; `app_bitmap.c/.h`,
`app_bitmap_text.c/.h`, `app_bitmap_scroll.c`; and `app_resource.c`,
`app_resource_single.c`, `app_resource_file.c`, `app_resource_position.c`,
`app_resource_transfer.c` and their public/internal headers. The preceding input
slice covers graphics-session capture/recovery and BASIC device dispatch.

- Sprite resources are streamed through the existing OS file API and shared
  VERA transfer helpers. The loader requires exactly 128 bytes, probes for an
  extra byte, closes every opened handle, checks its destination range/alignment
  and permits partial VRAM changes on failure. The consumer hides sprites and
  publishes image validity only after success. Retain this low-memory contract
  rather than adding a second full-image buffer or private BASIC loader.
- Visibility-only hiding preserves sprite configuration. Session cleanup clears
  owned sprite attributes and restores display/palette/viewport state. Those
  similar loops have different ownership effects; merging them would change
  behavior. Hardware sprite 1 remains reserved for the shell cursor.
- Bitmap text is opaque 8x8 font rendering with explicit read addresses for the
  existing Z80 VERA read behavior. Scrolling uses separate read/write ports and
  bounded checkpoints; clear uses the existing block-fill backend. Preserve
  these hardware contracts instead of replacing them with a generic byte loop.
- Line drawing uses bounded integer error accumulation; circle drawing reflects
  a midpoint octant and clips through the shared pixel operation. Source
  comments now explain their arithmetic bounds and clipping. Recognizing an
  algorithm does not establish an imported implementation or upstream license;
  no external code is introduced by this batch.
- Resource loading registers ownership only after success and releases partial
  banks on failure. Segmented files reuse that loader and the existing object
  API; native transfer helpers keep bank-safe workspace below `$4000` and use
  direct transfers for already-flat buffers. No private mapper/FAT implementation
  or additional BASIC-only copy of these SDK services is needed.
- Single-object and segmented resource adapters remain separate link units.
  Consumers should pay only for the file view they use. The older generic VERA
  object-upload API is currently covered by control fixtures rather than a live
  app call; this alone is not evidence that a published SDK helper should be
  deleted. Its caller-owned object lifetime and cancellation remain intact.

No behavioral media/resource change is needed for this commit. Shared source
reuse must preserve target memory placement, cancellation, partial-transfer
rules and the existing native fast paths.

## A24: constrained-memory EOF follow-up

Follow-up complete: [resource EOF recovery](RESOURCE_EOF_RECOVERY.md) reproduces
the four boundary failures and fixes them through the existing file-read ABI.
Both-compiler fixtures and native one-free-bank MODPLAY guest checks pass. The
source-review account below is retained as the original finding, not open work.

Source review identifies an existing limitation, not a new regression: the
unsized `app_resource_load_part` allocates the next bank before attempting a
read. An empty stream can need a temporary bank; EOF exactly at a 16 KiB bank
boundary can require one spare bank beyond the returned object's payload.
With no spare bank, it can return `APP_RESOURCE_BANK_ERROR` even when the payload
itself would fit. Failure cleanup releases the partial allocation rather than
publishing an incomplete object.

Follow-up: reproduce zero/16 KiB/32 KiB/48 KiB EOF with exactly enough free banks,
then assess a shared size/EOF service or sized-load contract. Include segmented
MOD resources, empty files, cancellation and catalog exhaustion. The current
file ABI has read/close but no size/peek operation; avoid an app-private FAT walk,
unsafe access to an unregistered bank, or a ROM/ABI expansion hidden in this
cleanup commit. No dedicated constrained-bank EOF fixture has been added yet;
this remains an open design/validation item.

## Validation and commit boundary

Existing shared-control, sprite-load and bitmap-text fixtures pass. They cover
resource cancellation/registration failure, caller-owned upload cleanup,
sprite size/partial reads/range/error/cancellation, font colors/wrapping/clipping
and stalled reads. The preceding parser/input slices retain the both-compiler
device/scroll and frontend fault fixtures, and focused VI/BASIC emulator cases.
No new manual hardware checklist is needed for this review.

```powershell
scripts/test_control.ps1
scripts/test_sprite_load.ps1
scripts/test_bitmap_text.ps1
```

Final logs use `output/logs/audit-close-*`; outputs stay under `output/tests`.
Only comments/documentation change in this media review, so its tests do not
establish a new media performance claim. The VI/BASIC measurements remain the
ones in their linked reports. ROM, SYSTEM, ATtiny and native game binaries remain
unchanged. The coherent commit includes VI lifecycle/gap movement, BASIC boundary
wrapper removal and retained-input recovery, shared fixture reuse and their
documentation. Remaining app/SDK, FAT read-only/insertion, logic and emulator/
tooling manual coverage stays open in the repository audit ledger.
