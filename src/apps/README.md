# Application source layout

Source categories mirror the managed SD card folders. CPU-specific startup,
syscall and measured native helpers remain under `src/platform/<cpu>`.

| Source | SD destination | Ownership |
| --- | --- | --- |
| `os/` | `OS/` | Shell commands, BASIC, VI and EDIT; larger apps retain their own subfolders |
| `utils/` | `UTILS/` | General utilities, SDRECV, MODPLAY and GAMECFG, including their private helpers |
| `games/` | `GAMES/` | Native games/demos and their private modules/assets |
| `diag/` | `DIAG/` | BENCH, SIEVE, VERADUMP, VERACOMP, VERAFX and their private helpers |
| `common/` | App-linked | Shared app contracts, platform transports, graphics/input, editor, settings and filesystem helpers |

`makefile` owns the installed COM groups and per-app source lists. Build scripts
own private overlay packages. Ordinary compiler intermediates remain in
`output/<cpu>`; managed card content is under `output/sd/<cpu>`. Shared source
does not imply a resident service or link unused functionality into every app.

Bare commands search the current directory, OS, DIAG, then UTILS. Game launch
and asset paths retain their existing contracts. Staging verifies canonical
COM copies and removes only aliases of the same managed names, preserving
unmanaged settings, music, user files and directories. Both managed emulator
images are refreshed after complete staging.

For a physical card copied onto an existing installation, also remove obsolete
root/OS/UTILS copies of BENCH.COM, SIEVE.COM, VERADUMP.COM, VERACOMP.COM and
VERAFX.COM if present. A copy operation does not propagate deletions. Deploy
the matching SYSTEM.BIN so bare commands can find DIAG. Existing ROMs work.
The new DIAG search precedes UTILS, but qualified legacy paths can still launch
an old file until it is removed from that physical card.

The layout move preserves app behavior; HELP and the resident shell change
only to report/use the additional search folder. Source and before/after binary
evidence are recorded in `docs/WORK_STATUS.md` and `output/experiments/app-layout/`.
