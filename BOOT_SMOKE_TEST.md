# JRE8BOS Boot Smoke Test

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
A>
```

Z80:

```text
JRE8BOS (Z80)
VERA ok
Loading STAGE0.BIN to $E700...
Loading SYSTEM.BIN to $8400... Loaded <decimal> bytes
JRE8BOS
A>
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
