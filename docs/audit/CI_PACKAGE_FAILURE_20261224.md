# Windows Actions package failure, 2026-12-24

Requested run: [51666372591](https://github.com/jrendean/JRE8BOS/actions/runs/51666372591),
source `ca94be07aa8e9ba666bcf11bee3b9754ec42c2f9`.
Public run/job metadata reports both portable GCC/Clang jobs succeeded and the
Windows build/test/package step failed. The log-download API requires additional
authentication (403 here); job annotations only give exit code 1 plus a nonfatal
Node runtime deprecation warning. The diagnosis below is independently reproduced
locally against that source's package configuration, not a claimed downloaded log.

## Cause and fix

The provenance change added five valid package files through CMake:
root LICENSE/COPYRIGHT.md and the Adafruit font LICENSE/README.md/glcdfont.c.
`emulator/tests/test_package.ps1` still required the previous exact payload list. Its
count guard rejected the extra notices as unexpected build/user payload.

Local reproduction passes all 29 native tests in the static-runtime package
build, creates the ZIP, then fails at exactly that count guard with
`Unexpected payload: packages must not contain guest images, settings or build products.`
Python-based optional gates are not configured in this fresh package build;
the existing development build's full host suite is checked separately.

The fix adds those five paths to the explicit required list and includes new
license/font identities in the byte-for-byte notice checks. The strict total-file
count and exclusion of guest ROMs, SD images, private settings and incidental
build output remain. The package README now records the resolved font source
and project GPLv3-only policy. Workflow path filters include root LICENSE and
COPYRIGHT.md so their future changes trigger package validation.

## Verification

Repacking the already tested static-runtime binaries and running the extracted
package check passes: exact files/notices, static MSVC runtime imports and
both-CPU CLI snapshot/overlay/debugger/input-protection smoke checks. The
package is extracted to a path containing spaces. No unrelated native rebuild
or full regression repeat is needed for an allowlist/documentation correction.

Local logs: `output/logs/actions-51666372591/`; metadata, the failing reproduction,
repack output and successful package validation are retained. This is local
validation; a new remote Actions result requires the fix to reach GitHub.
