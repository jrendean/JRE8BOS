# Third-party inventory

The W65C02S and Z80 cores from [floooh/chips](https://github.com/floooh/chips) are vendored
under `chips/`. See [its provenance](chips/README.md) for the exact revision,
hashes, license and known integration limits. No X16 source or ROM is imported.

The VERA audio implementation translates rev4 volume tables and sample-level
rules from the module's MIT-licensed RTL. See
[VERA reference provenance](vera-reference/README.md) and retain its license
alongside the CPU notices when distributing binaries.

Only VERA-related X16 components are currently proposed for reuse: video,
PSG/PCM, SPI, and possibly SD protocol support after individual audits. No
whole-X16 fork or X16 CPU/memory/RTC import is planned. For each import record:
upstream URL and pinned commit, file hashes, copyright/license notices,
transitive dependencies, local changes, installed-VERA compatibility, and tests.
Keep required notices in source and packaged binary materials. Never fetch
moving upstream source automatically as part of a normal build.
