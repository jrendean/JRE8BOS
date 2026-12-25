# PC uploader stored-file verification, 2026-12-24

The companion now waits for SDRECV to restore its shell after CLOSE and runs
the installed CRC32 utility over the same serial connection. It reports success
only after the named stored file matches the expected CRC. Prompt waits are
bounded to 60 seconds. Cancellation and failed-transfer cleanup also wait for
the shell before closing the port. Receiver binaries and protocol are unchanged.

A stored mismatch or an unavailable verifier cannot undo an already committed
file. The error explicitly records that outcome and asks for verification before
retrying. Uploads named CRC32.COM require explicit `-NoReadback`, so the new
verifier is not automatically executed. Bootstrap mode still waits for the shell
and reports a transfer CRC, clearly marking stored verification as skipped.

The affected complete PC fixtures pass: framed client boundaries/retries/cancel,
preflight/path/size checks, cached types, both prompt forms, relative paths,
high-bit checksums, wrong stored CRC, wrong filename, missing CRC32, bounded
prompt timeout and the bootstrap guard. The helpers are loaded from the real
companion AST into a deterministic console fixture; no port is opened by these
readback fixtures.

Both physical boards pass the actual companion's create, replace, empty-file
readback and overwrite-refusal/shell recovery. The 6502 additionally passes
production reconnect/cancel, a 65535-byte transfer plus automatic readback
(`A113DDF0`, 175.2 seconds including readback), and explicit bootstrap of a
scratch file named CRC32.COM. That file is never executed; its contents are
then independently verified with the installed utility. All these accepted
runs remove their own scratch files and restore their root prompts.

Evidence: `output/logs/sd-upload-physical-20261224/pc-readback-tests.log`, each
CPU's `pc-readback-*` logs/receipt and the 6502 `pc-bootstrap-*` files. The
preceding full native/root/32-host evidence applies to unchanged code; only
the affected PC fixtures and physical companion workflows are repeated here.
No new CPU ROM, app or SD-card copy is required for this PC-only change.

This does not close the [intermittent Z80 stability investigation](SD_UPLOAD_PHYSICAL_20261224.md).
