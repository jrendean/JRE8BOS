# Transient App Ctrl-C Plan

## Goal

Make Ctrl-C request a clean cancellation from normal transient applications.
The result should feel familiar to CP/M/DOS users without allowing a partially
written file, selected bank window, or VERA display mode to be abandoned by an
asynchronous resident kill operation.

## Contract

- The input adapter and UART provide Ctrl-C as character value `0x03`.
- Ctrl-C is a request, not an interrupt that forcibly unwinds an app.
- Apps check it at safe checkpoints and branch to their normal cleanup path.
- Cleanup restores any direct VERA mode, hides/reclaims private sprites, closes
  handles, releases all banked objects, and returns from `transient_main`.
- The shell remains responsible for displaying the next prompt. Its own line
  editor may later clear a partially typed command on Ctrl-C.

The first helper is app-linked, not a resident ABI vector:

```c
unsigned char app_control_event_is_abort(const os_input_event_t* event);
unsigned char app_control_poll_abort(void);
```

`app_control_event_is_abort()` lets interactive apps such as `EDIT.COM` and
games inspect an event they already polled. `app_control_poll_abort()` is for a
busy, noninteractive command such as a copy or upload loop; it polls one queued
event and returns nonzero only for Ctrl-C. Such commands may discard unrelated
keystrokes while busy, which matches their current no-input behavior.

Do not make the OS asynchronously terminate an app. The resident system cannot
know whether the app has mapped graphics state, owns banked data, or is midway
through a filesystem mutation. A cooperative contract is portable to 6502, Z80,
and future 8088/8086 targets and adds no resident `SYSTEM.BIN` cost.

## Rollout

1. Add the small app-local helper and a `UTILS/INPUT` diagnostic check for
   translated Ctrl-C from serial and ATtiny keyboard input.
2. Add safe checkpoints to long-running, noninteractive apps: file copy/move,
   `BANK LOAD`, VERA file/resource uploads, and benchmark loops.
3. Use the event form in `GAMES/GAME.COM` and `EDIT.COM`, whose loops already
   poll input continuously.
4. Specify each app's cleanup before inserting the first cancellation check.
   For write operations, cancellation is checked only between bounded I/O units;
   the first implementation does not promise transactional rollback.

## Historical Reference

CP/M traditionally treated Ctrl-C as a warm-start escape to the command
processor. MS-DOS checked Ctrl-C/Ctrl-Break during console I/O and other DOS
calls, then dispatched its Ctrl-C handler. JRE8BOS uses the safer cooperative
part of that user experience because transient apps own their resources.

- [CP/M 2.2 reference](https://bitsavers.org/pdf/xerox/820-II/9R80448_820-II_CPM_2.2_Reference_Jun82.pdf)
- [MS-DOS 2.0 syscall notes](https://github.com/microsoft/MS-DOS/blob/main/v2.0/source/SYSCALL.txt)
