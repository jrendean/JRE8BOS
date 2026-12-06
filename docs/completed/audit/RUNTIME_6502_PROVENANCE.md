# 6502 ROM runtime provenance and reconstruction

2026-12-05. Investigation complete: the archive's origin and a functionally
reproducible reconstruction are established. No production library, make recipe,
ROM, SD image or firmware is replaced by this investigation. No hardware retest
is required: reconstruction produces the exact hardware-accepted ROM bytes.

## Findings

`src/platform/6502/rom/runtime/sbc.lib` is cc65's `supervision.lib` with a custom
startup object. All **508 other members match the installed base byte for byte**.
Both archives have the same 509 member names. Only `crt0.o` differs, and rebuilding
that object from the checked-in `crt0.s` reproduces the existing ROM exactly.

This matches Bruce Reidenbach's
[custom-runtime recipe](https://cc65.github.io/doc/customizing.html): copy
`supervision.lib`, assemble the custom startup, and replace its `crt0` member.
The guide's relevant section is "Custom Run-Time Library Creation" (section 4).
The original user's exact shell commands are not recorded; the member comparison
and reconstruction independently establish the composition.

Archived startup metadata identifies `ca65 V2.19 - Git cc3c40c`, input `crt0.s`
and `C:\cc65\asminc/zeropage.inc`. Stock runtime members carry that same
translator identity and cc65 source filenames. The full verified upstream
revision is [`cc3c40c54e51b2d9a22b63c85c418a2b11763377`](https://github.com/cc65/cc65/tree/cc3c40c54e51b2d9a22b63c85c418a2b11763377).
The installed assembler/compiler/linker report that revision too. The retained
[cc65 license](../../../src/platform/6502/rom/runtime/LICENSE.cc65) matches the
[license at that revision](https://github.com/cc65/cc65/blob/cc3c40c54e51b2d9a22b63c85c418a2b11763377/LICENSE).
The startup example's separate attribution record remains in the runtime README.

| Evidence | SHA256 |
| --- | --- |
| Checked-in `sbc.lib`, 1,381,927 bytes | `363F542A6D90E90530FFEA0933DD6616C8507C9CD16842C11D1C4CD5C0AAF1F7` |
| Installed `supervision.lib`, 1,384,830 bytes | `FE139429614AF54874687CB2C2A7317FD7285357F98A779A6FD348FE1D6CA746` |
| Existing ROM, original-archive relink, reconstructed-archive relink (all equal) | `D81DD71CB653EAA2C86CAF796355BA9615083B9279B7BBD40626AF3B18FA7EBB` |
| Retained/pinned cc65 license | `8E87AE93BBC45DBE3DEF75C8B20BA2905B052DDF766FE61D55B8E16A807D57F3` |

The `.lib` itself is not claimed byte-reproducible: objects include historical
timestamps, source paths and line/debug metadata. The proven invariant is exact
linked ROM content, not a reconstructed historical build environment.

## What reaches guest memory

The current ROM links **71 of 509 members**. The map attributes 1,349 CODE bytes,
28 STARTUP bytes, 12 ONCE bytes and 40 initialized DATA bytes to them: **1,429
ROM payload bytes**. DATA also occupies 40 bytes of RAM; ZEROPAGE occupies 26.
The archive's 1.38 MB size is a host artifact, not a guest allocation. Removing
unreferenced members would not recover ROM or RAM in this build.

[RUNTIME_6502_LINKED.csv](RUNTIME_6502_LINKED.csv) records every linked member,
object size/hash and comparison with the installed base. The generated full
509-member inventory remains under ignored `output/experiments/runtime-audit/members.csv`.
Startup, zero-page storage, initialization, arithmetic and C stack helpers are
live dependencies; the adjacent source is not dead merely because it is archived.

## Reproduce without changing hardware artifacts

Use the documented cc65 installation, including its libraries and `asminc`:

```powershell
powershell -File scripts/audit_6502_runtime.ps1 -VerifyRom
```

The script requires the existing ROM map and retained objects from a normal
`make rom_6502` build. It confines extraction/reconstruction/relinking to ignored
`output/experiments/runtime-audit`; it never overwrites the checked-in archive or the normal
ROM image. It performs these checks:

1. Compare archive member sets and verify 508 exact stock objects with only
   `crt0.o` customized. Extracted member names must be simple local filenames.
2. Dump the startup's recorded translator/source metadata; assemble the checked-in
   startup and replace `crt0.o` in an output-only copy of `supervision.lib`.
3. Relink the retained production objects with both the original archive and the
   reconstructed one. Both must hash-match the existing ROM, guarding against
   stale or mismatched objects/maps as well as reconstruction errors.

Object/library order matters: `run_program.s.o` follows the archive in the
production command. Moving it before the archive changes addresses. The script
preserves the map's ordering and refuses a mismatched relink. It does not assume
every `.o` left in an output directory belongs to the current ROM.

For a fresh machine, build the normal ROM first. For an offline provenance check
without relinking, omit `-VerifyRom`; the installed stock library still must match
the archived member baseline. No source downloads occur during this audit script.

## Disposition

Keep the accepted production library in place. The reproducible recipe removes
the maintenance dependency on an unexplained binary. Moving library creation
into ordinary builds or replacing the archive is optional later work, with the
same identity checks; neither is necessary to complete this investigation.
