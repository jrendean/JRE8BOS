# Repository scripts

Use the existing `make` targets for normal builds and tests. Direct script
entrypoints are grouped by purpose:

| Folder | Contents |
| --- | --- |
| [build](build/) | Build frontends, generated assets, SD staging/images and compiler wrappers |
| [test](test/) | Test runners; fixtures, models and independent references remain under `tests/` |
| [validation](validation/) | Memory/size gates, capacity inventories, provenance and source/license audits |
| [performance](performance/) | Profiling, compiler sweeps, benchmark captures and performance reports |
| [utils](utils/) | Toolchain activation, PC serial upload/backup, captures and maintenance utilities |
| [common](common/) | Dot-sourced toolchain, compiler, overlay, staging, map and serial helpers |

Examples from the repository root:

```powershell
. ./scripts/utils/activate_toolchain.ps1 -Quiet
make 6502_build
make z80_build
make test
powershell -ExecutionPolicy Bypass -File ./scripts/utils/sd_upload.ps1 -Port COM3 -InFile ./myfile.bin -Destination A:/MYFILE.BIN
```

The files have moved; flat-root compatibility wrappers are not retained. Make,
CI, packaging and current documentation use the new paths. Historical completed
reports and audit inventories retain their recorded paths; the
[old-to-new mapping](../docs/tools/SCRIPT_LAYOUT_20261224.csv) locates those tools.
No board connection is needed to build or run software tests. Serial captures,
uploads and physical benchmarks remain explicit utility/performance operations.
