# System input preferences

## Mouse wheel direction

Exit the current application and use either shell command:

```
ECHO INVERT > A:/OS/WHEEL.CFG
ECHO NORMAL > A:/OS/WHEEL.CFG
```

The first reverses the hardware's wheel direction; the second restores the
default. `DEL A:/OS/WHEEL.CFG` also restores the default. The setting takes effect
at the next shell prompt, applies to applications using normal OS input, and
survives reboot. HELP lists both commands. The absolute path works from any
current directory. No configuration file is shipped, so updates preserve an
existing preference rather than overwriting it with a default.

EDIT document scrolling, its Open/Save lists and the shared file picker all use
the same resident policy. VI stays keyboard-only. `INPUT POLL` observes normal
OS events; `INPUT READ` is a raw adapter diagnostic and retains hardware bytes.
Programs bypassing the OS input path likewise retain their raw behavior.

## Storage and event contract

The resident loader accepts exactly the case-insensitive word `INVERT`, with
optional trailing CR/LF, in at most eight bytes. `NORMAL`, absent, empty,
unreadable, oversized or malformed files select normal direction. It reads at
most nine bytes (the ninth detects oversized input) and always closes an opened
handle. The loader runs at boot and the next shell boundary after media/FAT
mutation invalidation. It does not access the card while polling input, nor
reread an unchanged preference at every prompt. External card changes require
the usual `MEDIA REFRESH` or reboot.

Only a normalized mouse-device wheel event with a zero high payload byte is
changed. Its signed low-byte delta is negated; -128 saturates to +127. Keyboard,
motion, buttons, status, other devices and malformed high payloads are preserved.
Existing OS ABI $002F, vectors and event layouts remain unchanged; no adapter
firmware, ROM or app-local inversion flag is needed.

The 6502 loader and two existing nonreentrant input dispatch functions use
source-local static locals to keep the kernel within its existing resident
window. Input state is already serialized through the resident queue; these
functions are not IRQ callbacks. This does not change global compiler flags or
the public ABI. SYSTEM.BIN measures 31,997 bytes on 6502 (three bytes of resident
headroom) and 26,949 on Z80; future resident additions need reclaimed space.
The new flag and loader locals use low BSS ($0200-$03FD total); the high
workspace remains exactly $2600-$2BFF. Full memory validation checks both,
in addition to the linked binary size.

## Verification

`make test_input_preferences` runs both compiler fixtures against the real
normalizer and loader. Tests cover all 256 deltas in both modes, unrelated
events/UART Ctrl-C, bounded parsing, missing/read-error cases, cache invalidation
and handle cleanup. Existing serial Escape coverage remains applicable.

`scripts/test/test_editor_guest.ps1 -Editor EDIT -OnlyCase edit-system-wheel` boots
both real guest systems with a stored INVERT setting, changes it through ECHO,
checks invalid-file fallback and deletion, and observes document/dialog/shared
picker behavior. Its private card images never modify staged user settings.
The user confirms physical wheel inversion and persistence across reboot on both
boards, 2026-12-24. [On-board storage/reload checks and acceptance](../completed/apps/APP_WORK_FOLLOWUP_PHYSICAL_20261224.md).
