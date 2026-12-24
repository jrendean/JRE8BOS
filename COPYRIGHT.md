# Copyright and license scope

Copyright (c) 2026 JR Endean, for project-authored portions.

JRE8BOS project-authored code, build/test scripts and documentation are licensed
under the **GNU General Public License, version 3 only**
(`SPDX-License-Identifier: GPL-3.0-only`). The complete, unmodified license text
is in [LICENSE](LICENSE). This selection does not automatically permit later GPL
versions. The owner selected GPLv3 and approved root/subfolder notices on
2026-12-24; individual file headers are optional and have not been bulk-added.

This grant covers project-authored parts, including maintained platform/firmware
source and original examples/test inputs. It does not claim ownership of imported
material or replace its terms. Existing copyright notices and component licenses
remain in force; see [THIRD_PARTY](THIRD_PARTY.md) and the exceptions below.
File copies distributed separately should retain an appropriate copyright/license
notice or travel with this scope statement and the applicable license texts.

## Retained third-party terms

| Material | Applicable record |
| --- | --- |
| Vendored CPU headers in `emulator/third_party/chips/` | Original zlib notices and credits, unchanged |
| VERA reference/derived portions | Frank van den Hoef's MIT notice and mooinglemur credit in `emulator/third_party/vera-reference/`; project-authored adaptations are GPLv3 and preserve those upstream terms |
| Default palette | Byte-identical MIT VERA data, copyright 2022 Frank van den Hoef; [assets/vera/LICENSE.vera](assets/vera/LICENSE.vera) and its source record |
| External CPU vectors | Existing MIT notices and authors in `emulator/tests/vectors/` |
| Legacy cc65 runtime examples/archive | Existing source attribution and `src/platform/6502/rom/runtime/LICENSE.cc65`; no project ownership is assigned to the originals |
| Linked external toolchain helpers | Their upstream terms and notices; [bounded runtime inventory](docs/audit/TOOLCHAIN_RUNTIME_NOTICES_20261224.md) |

Tool-generated fitter reports, fuse files and captured/reference data are not
relabeled as wholly project-authored. Preserve their vendor notices and recorded
source/fixture terms. A source-code license does not assign ownership to a tool's
generated text or to an upstream implementation used as a reference.

## Unresolved-source exceptions

No blanket project GPL grant is asserted for the following unresolved files:

- `src/drivers/agfa_font_code437.c`
- `src/drivers/font_code437_8x8.bin`
- `emulator/src/devices/lcd.c`
- `src/load/lcdtest.asm`
- `src/drivers/driver_vera_sd.c`

Their existing credits/provenance comments remain. The precise unresolved
portions and closure conditions are in [PROVENANCE_PENDING](docs/audit/PROVENANCE_PENDING.md).
The root license supplies no missing third-party permission. These exceptions
must be resolved or appropriately excluded before claiming a fully cleared
redistribution package. A GPL label alone does not clear every combined binary.

When conveying covered source or binaries, retain the applicable notices and
meet GPLv3's corresponding-source and other applicable distribution requirements.
Nothing here grants rights to unrelated trademarks or replaces upstream terms.
