# JRE8BOS Boot Smoke Test

For current application milestones after boot, use [VI.md](apps/VI.md) and
[BASIC_REFERENCE.md](basic/BASIC_REFERENCE.md). Audio hardware remains a separate
open test in [VERA_AUDIO_BRINGUP.md](completed/audio/VERA_AUDIO_BRINGUP.md); graphics/boot success
does not establish audible PSG output. Ongoing measured performance/memory
checks are tracked in [NEXT_WORK.md](NEXT_WORK.md).

Run this after flashing a new ROM or replacing SD artifacts. It is intentionally
short: the goal is to catch boot, memory-map, FAT, transient-app, and console
regressions before deeper testing.

## Expected Boot Shape

6502:

```text
JRE8BOS (6502)
VERA ok
Loading STAGE0.BIN to $1000...
Loading SYSTEM.BIN to $8100... Loaded <decimal> bytes
JRE8BOS
A:\>
```

Z80:

```text
JRE8BOS (Z80)
VERA ok
Loading STAGE0.BIN to $E700...
Loading SYSTEM.BIN to $8400... Loaded <decimal> bytes
JRE8BOS
A:\>
```

## Minimum Command Check

```text
mem
mem map
dir
ls
dir /v
type hello.txt
cat hello.txt
touch smoke.tmp
dir smoke.tmp
del smoke.tmp
status
```

Expected result:

- `mem` reports the correct CPU and `ROM reclaimed`.
- `mem map` shows the current transient, workspace, OS, system, and I/O ranges.
- `dir` runs `DIR.COM`; `ls` aliases to the same command. Both list the SD root
  without the slower disk metadata footer.
- `dir /v` lists the SD root and prints the disk metadata footer.
- `type` and `cat` can read the same test file.
- `touch` creates `SMOKE.TMP`.
- `del` removes `SMOKE.TMP`.
- `status` returns `status $00` after the delete.

## Host-Side Checks Before Flashing

Run:

```text
make 6502
make z80
make validate
make size
```

The validation step checks static memory-map hazards such as stage/system
overlap, ROM stack margin, app load origins, app size limits, high-BSS bounds,
and OS command/cache pages. It does not emulate SD-card timing or hardware signal
quality, so hardware smoke testing is still required.

## Optional RTC Check

With the MCP7940N and buffered I2C wiring installed, run:

```text
date /t
date 10-30-2026
date /time 12:34:56
date /t
i2c
```

On a fresh RTC, bare `date` displays that the date is not set and prompts for
`mm-dd-yyyy`. Bare `date` displays both date and time; `date /time` displays and
prompts for a 24-hour time. `I2C.COM` contains the bus scan and RTC SRAM/phase
diagnostics. See `docs/completed/RTC_PLAN.md` for the pre-power voltage checks and
battery-retention test.
