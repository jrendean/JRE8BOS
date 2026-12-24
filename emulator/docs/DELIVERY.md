# Emulator delivery and CI

The failed Windows job in [run 51489066334](https://github.com/jrendean/JRE8BOS/actions/runs/51489066334)
passed all 29 tests, archive generation and extracted-runtime acceptance.
Its final expected manifest-overwrite rejection left LASTEXITCODE=1;
Actions' PowerShell wrapper propagated that stale result after the script
printed success. `smoke_state.ps1` now explicitly exits zero after all checks,
while unexpected results still throw. A fresh PowerShell process using the
Actions-style exit-code wrapper passes the focused regression. The final actual
`package.ps1` entry also passes in a fresh PowerShell script-file process with
exit code 0, complete MSVC tests and extracted CLI acceptance. Both extracted
desktop profiles pass separately. Evidence: `output/logs/emulator-final-actions-entry.log`
and [current acceptance](WORK_STATUS.md#final-installed-profile-verification-2026-12-23).
The fix is committed locally; a GitHub rerun awaits a push.

Build the Windows x64 ZIP from a normal PowerShell session:

```powershell
./emulator/package.ps1
```

This uses the existing Visual Studio discovery/build entry point with
`-StaticRuntime`, an isolated `output/emulator/package-build` tree and CTest.
CPack writes `output/emulator/packages/jre8emu-0.1.0-windows-x64.zip`.
`-BuildDir` and `-OutDir` select other output folders. The ZIP includes the
headless and desktop executables, launcher, image builder, usage/accuracy
records, dependency sources containing embedded CPU credits and retained
notices. No guest ROM, SD image, saved state, local INI or test binary is bundled.
`build-info.txt` records the configure-time source revision, dirty state,
compiler and runtime policy. This is a local development artifact, not a
published release or a licensing clearance for the recorded unknown LCD font.

The static MSVC runtime removes the VC redistributable prerequisite. Windows
system DLLs and optional XInput remain OS dependencies. Run the extracted
`run.ps1` with explicit `-Machine`, `-Rom` and `-SdImage`; it resolves supplied
paths before setting the package directory and keeps settings in that package.
The image builder and notices are ordinary installed files: packaging reuses
the same CMake targets and guest image builder as development builds.

`emulator/tests/test_package.ps1 -Archive <zip>` extracts to a fresh folder with
spaces, checks the exact payload, compares retained notices/header bytes,
examines both executables' imports with MSVC `dumpbin`, and runs the both-CPU
CLI state fixture from the extracted executable. Invoke through `package.ps1`
to initialize the compiler tools automatically. Optional `-GuestSmoke` also
runs desktop acceptance with the checkout's existing guest ROM/staging files;
those files are not required by CI and are not added to the package.

`.github/workflows/emulator.yml` runs on relevant pushes, pull requests and
manual dispatch. Linux GCC and Clang configure/build with CMake and execute
CTest, requiring Python 3 for the portable CLI test. Windows builds with MSVC,
executes native tests and verifies the ZIP. Artifact upload retains the package
and CTest logs; it does not create a GitHub Release. Actions use verified pinned
revisions and read-only repository permission. Remote execution requires pushing
the workflow; local validation cannot claim a hosted Actions run.

The portable CLI fixture uses only Python's standard library. Its independent
encoders supply valid and malformed overlay/replay files, check persistence,
snapshot continuation, replay determinism, initial-state mismatch, corrupt
loads and input-file protection. CTest's C fixtures additionally cover pending
device transactions and completed guest SD writes. Ordinary C builds do not
require Python; use `-DJRE8EMU_REQUIRE_PYTHON_TESTS=ON` to require the CLI gate.

External workflow dependencies (not imported into the runtime): GitHub
`actions/checkout` v4.2.2, revision `11bd71901bbe5b1630ceea73d27597364c9af683`,
and `actions/upload-artifact` v4.6.2, revision
`ea165f8d65b6e75b540449e92b4886f43607fa02`, both MIT, unmodified upstream
Actions. Links: https://github.com/actions/checkout and
https://github.com/actions/upload-artifact. The package layout and runtime
selection use CMake's documented install/CPack and MSVC_RUNTIME_LIBRARY
contracts; no external packaging implementation is copied.

Package validation follow-up, 2026-12-24: the explicit payload allowlist now
includes root GPL scope and the retained Adafruit font source/notice. This fixes
the Windows-only packaging failure after provenance closure while retaining
the exact-file-count guard. [Cause, reproduction and checks](../../docs/audit/CI_PACKAGE_FAILURE_20261224.md).
