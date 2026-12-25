# Local MOD test corpus

Put original MOD files in tests/fixtures/mod/local/. That directory is ignored
by Git. Keep the originals and names; tests and explicit local staging copy
supported files to ignored images/SD trees. Do not commit or publish supplied
music without separate authorization.

Restore the hardware samples after cleaning/recreating the SD staging trees:

```powershell
scripts/build/stage_mod_samples.ps1 -Machine all -IncludeLocal
```

This creates `output/sd/<cpu>/MODS` and refreshes both managed emulator images.
Without `-IncludeLocal`, it stages only the original PROBE, PAN and STRESS
fixtures. Normal application builds do not bundle the private music corpus.

Restore the hardware samples after cleaning/recreating the SD staging trees:

```powershell
scripts/build/stage_mod_samples.ps1 -Machine all -IncludeLocal
```

This creates `output/sd/<cpu>/MODS` and refreshes both managed emulator images.
Without `-IncludeLocal`, it stages only the original PROBE, PAN and STRESS
fixtures. Normal application builds do not bundle the private music corpus.

The current [MODPLAY](../../../docs/audio/MODPLAY.md) candidate tests 1979AA and
STARWAR to completion and AIRWOLF/TAKME for 30 seconds per CPU. AIRWOLF!.MOD
is staged as AIRWOLF.MOD because the image builder excludes !; bytes do not
change. Native builds support raw files up to 262140 bytes, with a limited
M.K. effect set. The larger 694 KB example still needs streaming work.

Generated PROBE and STRESS are original deterministic fixtures created by
tests/mod/create_fixtures.ps1; they require no supplied music. Other generated
fixtures exercise invalid files, exact segment size and capacity failures and
are kept in private test images, rather than the hardware test folder.

Initial read-only inventory and original hashes are in
[MOD_ASSESSMENT](../../../docs/completed/audio/MOD_ASSESSMENT.md). Re-run scripts/utils/inspect_mod.ps1
after adding files. Useful local notes include expected sound, channel count,
tracker dialect and unusual effects. Higher quality, broader compatibility and
tracker editing remain separate measured work.
