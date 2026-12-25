# Script layout, 2026-12-24

The 126 previously flat scripts now live in six purpose folders. The
[script guide](../../scripts/README.md) describes entrypoints and examples;
the [migration inventory](SCRIPT_LAYOUT_20261224.csv) maps every former path.

| Folder | Existing files moved |
| --- | ---: |
| `scripts/build` | 26 |
| `scripts/common` | 7 |
| `scripts/performance` | 27 |
| `scripts/test` | 42 |
| `scripts/utils` | 14 |
| `scripts/validation` | 10 |

Make targets retain their names. Script imports, repository-root discovery,
compiler wrappers, CI path filters, editor tasks, current documentation and
portable tool bundles use the new paths. Test fixtures mirror the categorized
bundle layout. Emulator packaging and desktop SD-image creation use
`scripts/build/create_sd_image.ps1`. No flat compatibility wrappers remain.
Historical completed reports and audit records can be located through the
migration inventory.

Both complete native builds and their memory gates pass. All 173 existing
native binary images match their frozen pre-move SHA-256 values, including
all 66 6502 images. This change requires no SD-card or ROM update.

The layout check parses all 121 PowerShell scripts and verifies moved files,
literal relative imports/assets, direct script calls and active Make/CI/editor
references. Compiler containment checks cover successful and intentionally
failing builds with paths containing spaces. Mocked VERA backup startup and
VERACOMP/VERAFX capture fixtures pass without board access. Both diagnostic
tool bundles stage successfully with categorized helpers and remove their
exact managed legacy flat aliases.
The relocated provenance verifier also passes its asset, font and notice checks.

A fresh static Windows emulator build passes all 29 configured host tests.
Its archive passes extraction into a path containing spaces, required-file,
license, runtime-linkage and both-CPU CLI checks. The normal desktop build
also succeeds with the updated SD-image helper path.

The final `make test` run passes all eleven root-suite groups: input, media,
BASIC, control, FAT, PSG, tooling, BRICKRUN, RAYCAST, MOD and game settings.
This run follows the implementation and targeted checks; the full suite was
not repeated for each individual path or documentation edit.

Local logs and frozen binary hashes are under
`output/logs/script-layout-20261224/`. `final-root.log` and `final-root.pass`
record the successful final root-suite run.
The boards remain off; the separately recorded Z80 console instability is
unresolved, and this host tooling change makes no hardware acceptance claim.
