# BASIC prototype checks

From the repository root:

```powershell
make app_6502_BASIC app_z80_BASIC
make test_basic
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/test_basic.ps1 -Guest
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/test_basic.ps1 -Guest -Full
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/test_basic.ps1 -Guest -Benchmark
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/test_basic.ps1 -Guest -ArraysOnly
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/test_basic.ps1 -Guest -FlowOnly
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/test_basic.ps1 -Guest -IoOnly
```

The default fixtures compile the shared engine with cc65 and run on sim65.
`-Guest` additionally runs identical fixtures with native MSVC, builds a small
guest acceptance runner against the existing Release CMake emulator library
`output/emulator/cmake-windows/jre8emu_core.lib`, and boots both 10 MHz boards
with their existing ROM/OS. It requires Visual Studio C++/SDK and previously
built SYSTEM.BIN ABI `0x002E` and matching BASIC.COM/BASIC.OVL/BASICIO.OVL/FWRITE.OVL packages.
See the emulator README for its existing CMake build;
this test does not change emulator device implementations or enable interrupts.

Guest acceptance exercises program edits, expressions, LOAD, malformed-load
preservation, LED commands, range errors, serial Ctrl-C, real SD SAVE/LOAD,
shorter/empty replacement, failed paths and protected runtime files, BYE and
command-line file execution. It makes isolated SD images and checks that base
images remain unchanged. No user's running desktop/session/settings are touched.
Artifacts go under `output/tests/basic/`. Core fixtures also use an in-memory
file callback; guest checks use the real FAT writer and SD protocol.
The bank-service guest probe checks cross-bank writes/readback, range rejection,
address wrapping, object ownership and flat-map restoration. Large source
fixtures cross 16 KiB and exercise replacement/deletion, streamed SAVE and
late-invalid/oversize LOAD preservation. Repeated file-mode runs check cleanup.
Native and full guest tests cover exactly 32,767 bytes, including streamed
SAVE/reload and rejection of a larger file. Sim65 uses a 2 KiB mock store to
fit the test machine, including the same exact-capacity and allocation failures.
Run `scripts/test_basic.ps1 -Guest -Faults` (or `tests/basic/smoke.ps1 -Faults`
after building the harness) for missing,
corrupt, truncated, wrong-CPU and old-version module checks. `-FlowOnly` runs
the new loop/subroutine guest cases: signed/nested loops, zero-trip bodies,
same-line returns, stack/range errors, SAVE/reload and positions/skips beyond
16 KiB. Core cases additionally check exact eight-frame limits, caller/callee
loop boundaries, RETURN unwinding, malformed syntax and cancellation cleanup.
`-IoOnly` tests live INPUT retry/range/Ctrl-C, file-mode input, DATA/RESTORE
beyond 16 KiB and missing/corrupt/truncated/wrong-CPU/old-version I/O modules.
Core fixtures also check backspace/Ctrl-U, overlong/empty input, CRLF, DATA
literal bounds, partial READ, DATA reset/preservation and continuation through
loops/subroutines. I/O uses a separate portable C module; the native test driver
drains requests and resumes the engine exactly as the guest frontend does.
Hardware and full dialect conformance,
stack high-water and broader execution-speed measurements remain outstanding.

## Fast checks and turbo

Headless guest acceptance already runs unthrottled, equivalent to desktop Turbo.
The CPU still advances at a simulated 10 MHz and the real UART/SD/device timing
models remain active. Turbo removes wall-clock pacing; it does not change MHz.
Use real-time pacing only when testing desktop pacing, audio or human input.

`-Guest` runs a short smoke test per CPU: bank API, boot, edit/RUN, SAVE/LOAD
and exit. `-Full` selects the longer general regression; `-Faults` includes it
plus damaged/missing module recovery. `-ArraysOnly`, `-FlowOnly` and `-IoOnly`
select focused suites. `-Machine 6502` or `-Machine z80` narrows any run.
Every guest case prints elapsed time. `-Benchmark` measures boot/module reload
cycles, SD sector reads and host seconds; set `JRE8BOS_BASIC_TIMING=1` for the
same per-command details in another suite. UART input waits for actual device
consumption and output drains, replacing fixed per-character/command delays.

The overlay loader streams a complete payload in one resident file-read call
and uses a 16-entry CRC table, retaining all integrity checks. In a 6502
`PRINT 1` benchmark with matching engine/I/O modules, SD reads fell from 824 to
108 and simulated cycles from 105,898,000 to 29,998,000 (3.5x fewer cycles).
Host command time was 7.8 versus 1.9 seconds in these runs; wall time varies
with host load. New quick smoke cases took about 9–11 seconds per CPU.
CRC fixtures check a bitwise reference across byte/seed combinations, a 32 KiB
pattern and the standard `123456789` vector. Guest corruption cases verify
the loader still rejects bad files.

Array acceptance covers DIM/zeroing, INPUT and READ targets, scalar separation,
SAVE/reload, 16 KiB crossings, maximum bounds/pool exhaustion and repeated
file-mode cleanup. Core cases additionally inject storage failures and
cancellation, exercise lifecycle rules and READ target-index snapshots.
