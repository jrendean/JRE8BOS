# Provenance and maintenance follow-up

Reviewed 2026-12-11. This completes the available-source investigation and
documentation reconciliation for the remaining provenance items. It does **not**
establish missing permissions. The external facts below remain open in
[THIRD_PARTY](../../../THIRD_PARTY.md); the accepted all-area audit stays closed.
No executable instructions, glyphs, palette bytes or deployment files change.

## Findings and remaining facts

| Material | Evidence established in this pass | Remaining fact / closure condition |
| --- | --- | --- |
| Agfa CP437 font | Fresh download of `agfa-monitor/vera/font_code437_8x8.bin` at `c99f9e17acc412d7bef01c86533682d946224125` matches the existing 2048-byte payload and recorded SHA256. The pinned repository tree contains no license file. Its README's educational/preservation statement does not supply explicit font terms. | Original font author and explicit applicable permission, or a separately reviewed replacement. CP437 describes encoding, not provenance. |
| Agfa palette | Fresh download of `agfa-monitor/vera/palette.inc` at the same revision supplies the same 512 bytes as the local reference and C initializer. Its README identifies Adrian Black's firmware authorship but does not identify the original palette data author/terms. | Explicit applicable data terms/origin, or a separately reviewed replacement. |
| Emulator LCD glyphs | The 95-glyph, 475-byte printable table has payload SHA256 `64958AFFCAC90004721ECBDAFD969A910691D425987CBA64F781E143D79D12D0`. It first appears at `e6646e2d8f4624366cbfbffb3e376245d74068e5`. Comparing all glyphs with pinned Adafruit GFX finds 41 differing glyphs, so that library is not an exact-source identification. | Actual import source/terms or an explicitly sourced replacement. Similar glyph shapes and another project's license do not resolve this table's history. |
| Legacy LCD `bfcheck` | Dincer Aydin's published `v_scroll.asm` contains the credited register-save, PPI direction, instruction-read, enable/read/disable, wait and restore sequence. Local code replaces `rlca; jp c,check_again` with `and $08; jp nz,check_again` for the local nibble wiring. The adapted routine and credit are already present at `768c239cffe81c8cb1c0e5b61fa1e825f4c14203` (`load/lcdtest.asm`). | Published source family and adaptation are now documented. Exact originally consulted example/version and applicable permission remain unknown; the fetched listing has no license grant. The optional legacy target is outside normal ROM/OS/app builds. |
| VERA SD reference | The first driver commit, `41f3b3f9b46b83cb1b8468d546a29687e9a1bb4c` (`drivers/driver_vera_sd.c`), already has all five X16 comparison comments. Pinned X16 `fat32/sdcard.s` identifies Frank van den Hoef, copyright 2020, and demonstrates response-bit, command, CCS and speed policy. Its repository license places otherwise unlisted code under BSD-2-Clause. | The original consulted revision and whether material was adapted cannot be recovered from these commits. The new pin is a comparison reference, not an asserted original import. Current X16 code has Auto-TX paths and predecrements its response counter: comments must not claim exact current implementation identity. |
| cc65 runtime examples | Earliest available local startup is `768c239cffe81c8cb1c0e5b61fa1e825f4c14203:platform/6502/system/crt0.s`. Existing Bruce Reidenbach attribution, cc65 notice, instruction comparison and archive reconstruction remain the established source evidence. | Original upstream download revision/date is not in local history. This is a historical metadata limitation; no repeat reconstruction or hardware acceptance is required to close the already accepted runtime investigation. |

No upstream authors have been contacted. No unknown-license data is relabelled,
and no font replacement is hidden in maintenance work.

## Public comparison references

- [Pinned Agfa tree and README](https://github.com/misterblack1/agfa_compugraphics_9000ps/tree/c99f9e17acc412d7bef01c86533682d946224125).
- [Dincer Aydin's v_scroll assembly listing](http://www.dinceraydin.com/files/v_scroll_asm.htm).
  Retrieved over HTTP; HTTPS failed certificate validation, which was not
  disabled. This unversioned page corroborates the existing local credit; its
  retrieval hash does not authenticate an original publication date or license.
- [X16 SD comparison](https://github.com/X16Community/x16-rom/blob/fbe32a60704f555c0515fe8d3cb76857eb56d670/fat32/sdcard.s)
  and [component license inventory](https://github.com/X16Community/x16-rom/blob/fbe32a60704f555c0515fe8d3cb76857eb56d670/LICENSE.md).
- [Adafruit GFX comparison font](https://github.com/adafruit/Adafruit-GFX-Library/blob/2f0b8dfb1ac8f1d8efefe6eca3d9b04dd8df4cf3/src/glcdfont.c)
  and [BSD notice](https://github.com/adafruit/Adafruit-GFX-Library/blob/2f0b8dfb1ac8f1d8efefe6eca3d9b04dd8df4cf3/license.txt).
  This source is a rejected exact match, not a new import or license assignment.

| Retrieved comparison file | SHA256 of retrieved bytes |
| --- | --- |
| Agfa font binary | `5F7E004A6C52D55A6B5BF7FDFFDA22F6858A5F2B3EB1BB42CA3C6C3AEA0712EC` |
| Agfa palette assembly | `64A9245401CCE346042B9D6E99788BBBFC35F2A171D29B75656B06B7D943E42C` |
| Agfa README | `89A31590CEC8DA944D6C5ADB7BB2E087407E4A902329E6F9F9AC1320A72CFB47` |
| Dincer v_scroll HTML | `EFCBEEEDC8C731D02C73B5FC27423DB45C90822C76D28680C72AE134A693B985` |
| X16 SD assembly | `A0C2BC945E3EE90B3C933C2FA2520F229B496F4F25412B3B693F51230FF7A7CF` |
| X16 component license inventory | `685B1A9332A0FED65BD04D7ED500AD6AEBB20472AD04E1B6A4E59496EE24F5F7` |
| Adafruit font | `BD6D60ECB9CC350A83F209D7C62DE2FE5F6CE3402D5598CDE2988B5B44E83E02` |
| Adafruit notice | `3E7BEDE50526352926C2283E640F2823D9F9F2165D1852044C4FB1BBAC283106` |

Downloaded comparison files and focused check logs live under
`output/experiments/provenance-2026-12-11/`. They are not build inputs.

## Maintenance and verification

Run `powershell -File scripts/verify_provenance.ps1` for an offline check of
the existing VERA asset payloads, pinned CPU headers/notices, VERA notice,
cc65 notice/archive and recorded LCD payload. The manifest
[PROVENANCE_FILES.csv](PROVENANCE_FILES.csv) identifies file bytes; a passing
hash is an integrity result, not a permission or correctness verdict. Normal
builds never download comparison material.

Active documentation now acknowledges implemented graphical PRINT/LOCATE,
current BASIC format 17 and completed RAYCAST physical comparison. Historical
audit findings direct remaining work to the current backlog rather than
reopening completed Escape/BENCH items. Relevant local links and unchanged
source instruction/data content are checked for this batch. No hardware repeat
is needed. Performance/memory/reuse review remains an ongoing development rule,
not a finite unperformed audit or an unmeasured optimization claim.

Validation on 2026-12-11: the offline verifier passes both VERA payload checks,
all six pinned-file checks and the LCD payload check. Fresh Agfa downloads match
the 2048-byte font hash and all 512 palette bytes. An indexed 95-glyph comparison
confirms the 41 Adafruit differences (`lcd-comparison.csv` in the experiment).
All 159 local link targets across the nine changed Markdown documents resolve.
Comment-stripped comparisons against HEAD confirm unchanged instruction/data
content in the three edited source files; `git diff --check` passes.
