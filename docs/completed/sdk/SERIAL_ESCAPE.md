# Shared serial Escape closeout

Accepted on both physical boards by user report, 2026-12-06. No hardware checks
remain pending for this batch. The current [decoder contract and test commands](../../sdk/SERIAL_INPUT.md)
remain in the SDK guide; this record retains the bounded evidence.

Fresh same-flags builds against parent `45debb2`:

| SYSTEM.BIN | Before | After | Change |
| --- | ---: | ---: | ---: |
| 6502 | 31349 | 31544 | +195 bytes |
| Z80 | 26415 | 26579 | +164 bytes |

Both resident size gates and memory validation pass. No application ABI layout,
editor files, ROM or ATtiny firmware changes are required.

All six native checks pass. User-visible first response to serial Escape,
including editor work, was:

| CPU clock | 6502 | Z80 |
| --- | ---: | ---: |
| 5 MHz | 15.00 ms | 19.20 ms |
| 10 MHz | 13.20 ms | 13.80 ms |
| 20 MHz | 10.75 ms | 11.70 ms |

These are emulator observations, not physical-board measurements or a general
editor speed claim. [Deployment identities](SERIAL_INPUT_MANIFEST.csv).

## Physical acceptance

The user reports all supplied steps work on both 6502 and Z80 with the recorded
SD-root SYSTEM.BIN updates and reboot:

- Escape alone leaves VI insert mode; arrows and subsequent typing still work.
- Escape alone cancels EDIT's Open dialog and returns typing to the document.
- Both editors exit back to the shell through the supplied discard/quit steps.

No ROM or ATtiny reflash was required. These are the scoped serial/editor checks,
not a repeat or expansion of prior file, audio or editor acceptance. No physical
latency measurement is claimed. [Current status](../../WORK_STATUS.md).
