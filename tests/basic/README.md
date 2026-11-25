# BASIC prototype checks

From the repository root:

```powershell
make app_6502_BASIC app_z80_BASIC
make test_basic
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/test_basic.ps1 -Guest
```

The default fixtures compile the shared engine with cc65 and run on sim65.
`-Guest` additionally runs identical fixtures with native MSVC, builds a small
guest acceptance runner against the existing Release CMake emulator library
`output/emulator/cmake-windows/jre8emu_core.lib`, and boots both 10 MHz boards
with their existing ROM/OS. It requires Visual Studio C++/SDK and previously
built BASIC.COM/BASIC.OVL/FWRITE.OVL packages. See the emulator README for its existing CMake build;
this test does not change emulator device implementations or enable interrupts.

Guest acceptance exercises program edits, expressions, LOAD, malformed-load
preservation, LED commands, range errors, serial Ctrl-C, real SD SAVE/LOAD,
shorter/empty replacement, failed paths and protected runtime files, BYE and
command-line file execution. It makes isolated SD images and checks that base
images remain unchanged. No user's running desktop/session/settings are touched.
Artifacts go under `output/tests/basic/`. Core fixtures also use an in-memory
file callback; guest checks use the real FAT writer and SD protocol.
Run `tests/basic/smoke.ps1 -Faults` after building the harness for missing,
corrupt, truncated and wrong-CPU module checks. Hardware and full dialect conformance,
stack high-water and execution-speed benchmarks remain outstanding.
