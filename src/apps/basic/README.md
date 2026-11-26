# JRE8BOS BASIC prototype

One C engine and one OS adapter build for both 65C02 and Z80; future ports use
the same language code when their C app runtime exists. This is the first
integer feasibility slice. See [the full language reference](../../../docs/BASIC_REFERENCE.md),
[the current profile](../../../docs/BASIC_COMPATIBILITY.md)
and [delivery plan](../../../docs/BASIC_PLAN.md) for implemented versus planned work.

Build with `make app_6502_BASIC app_z80_BASIC`. Deploy BASIC.COM, BASIC.OVL,
BASICIO.OVL and FWRITE.OVL together under `OS`, with SYSTEM.BIN ABI `0x002E`
or later; matching version-5 modules are required. Normal `apps_6502`/`apps_z80`
staging copies that package and examples into `BASIC` on each SD tree.
Staging automatically refreshes the managed emulator SD image. The PowerShell
launcher also checks for manual staging edits; reopen an existing emulator
session to use a refreshed image.
On the machine:

```text
A:\>BASIC
10 A=1
20 PRINT A
30 A=A+1
40 IF A<=5 THEN 20
RUN
LOAD "BASIC\COUNT.BAS"
RUN
SAVE "BASIC\MYPROG.BAS"
NEW
LOAD "BASIC\MYPROG.BAS"
RUN
LED 1,1
BYE
A:\>BASIC BASIC\COUNT.BAS
```

The core has no OS addresses, hardware access, native serialized pointers,
malloc or libc numeric formatting. Its host boundary supplies console,
cancellation, ASCII files and LEDs. Guest reads use the OS file ABI; LEDs reuse
the platform driver. SAVE creates/replaces ASCII files through a shared app-local
FAT writer overlay, including empty programs. Source uses two 32 KiB bank
objects for transactional edits/LOAD; SAVE streams the active object. Variables
and transfer buffers remain in fixed RAM during code switches. Startup needs
four free app banks and two catalog slots. DIM lazily allocates one extra
32 KiB object (two banks and one slot); exit releases all objects. See
[the overlay contract](../../../docs/APP_OVERLAYS.md).
Emulator writes remain volatile: SAVE persists within the current emulator
session; physical hardware writes the actual SD card.

The guest polls Ctrl-C at statement boundaries through the existing shared
OS input-event API, including serial input. The profile is small:
32,767 source bytes, 79-byte numbered lines, single-letter integer variables and
bounded expression nesting. FOR/NEXT supports captured bounds, signed STEP
and zero-iteration skips; GOSUB/RETURN resumes after a colon or on the next
line. There are eight active loops and eight pending calls. See FLOW.BAS for
an example: `BASIC BASIC\FLOW.BAS`. Real numbers, strings, multidimensional
arrays, richer loops, other devices and broader recovery remain scheduled work.

INPUT accepts one signed decimal integer with optional prompt, retry and
Ctrl-C. DATA/READ/RESTORE scan integer declarations through logical bank
positions. Try `BASIC BASIC\INPUT.BAS` and `BASIC BASIC\DATA.BAS`.
The engine yields before BASICIO is loaded, then resumes with text, variables,
loop/call stacks and DATA position intact. Keep all module files on the SD card.

`DIM A(5)` creates six zero-valued integers indexed 0..5; scalar A remains
separate. Arrays work in expressions, assignments, INPUT and READ. Try
`BASIC BASIC\ARRAYS.BAS`. RUN/NEW/successful LOAD clear arrays; SAVE writes
only source. DIM, PRINT and LED also use the I/O overlay to preserve the
6502 stack/layout gate. Each active overlay rebinds its storage callbacks.
See [test commands and turbo behavior](../../../tests/basic/README.md#fast-checks-and-turbo).
