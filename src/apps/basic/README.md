# JRE8BOS BASIC prototype

One C engine and one OS adapter build for both 65C02 and Z80; future ports use
the same language code when their C app runtime exists. This is the first
integer feasibility slice. See [the full language reference](../../../docs/BASIC_REFERENCE.md),
[the current profile](../../../docs/BASIC_COMPATIBILITY.md)
and [delivery plan](../../../docs/BASIC_PLAN.md) for implemented versus planned work.

Build with `make app_6502_BASIC app_z80_BASIC`. Normal `apps_6502`/`apps_z80`
staging puts BASIC.COM in `OS` and examples in `BASIC` on each SD tree.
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
LED 1,1
BYE
A:\>BASIC BASIC\COUNT.BAS
```

The core has no OS addresses, hardware access, native serialized pointers,
malloc or libc numeric formatting. Its host boundary supplies console,
cancellation, ASCII files and LEDs. Guest reads use the OS file ABI; LEDs reuse
the platform driver. SAVE in the default guest build reports Unsupported.
`BASIC_FAT_SAVE` is only an isolated link-measurement experiment; it is not a
supported build profile because the current writer does not fit.

The guest polls Ctrl-C at statement boundaries through the existing shared
OS input-event API, including serial input. The profile is small:
511 source bytes, 79-byte numbered lines, single-letter integer variables and
bounded expression nesting. Real numbers, strings/arrays, richer loops, other
devices, banked storage and a complete SAVE design remain scheduled work.
