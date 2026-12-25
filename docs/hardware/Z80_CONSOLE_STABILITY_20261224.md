# Z80 console stability follow-up, 2026-12-24

The owner reports everything working after the requested keyboard-only check
and directs that the intermittent blank display/console stall be considered
solved. It is **resolved for now by owner acceptance**. Its cause remains
unknown; no production fix is claimed. Reopen only if the symptom recurs.

The earlier
[physical upload record](../tools/SD_UPLOAD_PHYSICAL_20261224.md) preserves the
failures, the owner's reset-button observations and incomplete diagnostic
attempts. Acceptance retains that evidence without establishing a software or
hardware cause.

The owner powered the Z80 for this session. COM4 uses 38400 baud, 8N1 and no
handshake; the confirmed cable has TX, RX and ground only. Windows identifies
the adapter/provider as FTDI, with installed driver version `2.12.36.20`.
No host driver, power-management, ROM, SYSTEM or VERA firmware setting changed.

## Independent UART and resident input comparisons

A temporary 718-byte UARTRAW application polls the UART directly and uses
bounded transmit waits. During its heartbeat loop it makes no resident input,
VERA drawing, SD or bank-switching calls. It reports a heartbeat, received-byte
count, sampled UART line errors and transmit timeouts. `D` requests a fresh
report; `Q` exits to the shell.

A 748-byte POLLRAW variant replaces direct UART receive polling with the
resident `input_poll` service. The service also polls the keyboard/mouse
adapter; ESC can invoke its bounded VERA scanline lookahead. Diagnostic output
still uses bounded direct UART writes. Thus this variant exercises resident
input processing without the full shell editor, its display drawing or SD
activity during the idle periods.

The raw application's prior emulator launch/report/exit check passes. The new
input-service variant passes its own launch, heartbeat, `D` and `Q`/shell-return
check on a four-sector-cluster guest image. The PC observer independently
checks LF and CRLF report parsing, partial-report rejection and fresh RX counts.
Each physical upload uses the normal uploader protocol and stored CRC32.COM
readback before execution.

Each application completes one 90-second idle interval with COM4 open and one
90-second interval with it closed. After reopening, a new `D` must increase the
RX count and return an advancing heartbeat; old buffered reports cannot satisfy
that condition.

| Application | Heartbeat: initial / open / closed | RX counts | Sampled errors / TX timeouts |
| --- | --- | --- | --- |
| UARTRAW | 0 / 45 / 91 | 1 / 2 / 3 | 0 / 0 throughout |
| POLLRAW | 0 / 4 / 9 | 1 / 2 / 3 | 0 / 0 throughout |

Both return to the ordinary shell and preserve all four checked RAM CRCs:

| Range | Before and after each comparison |
| --- | --- |
| `$0000-$00FF` | `C2CC9AE4` |
| 108-byte OS vector table at `$FD00` | `ACAACC8F` |
| Three-byte call gate at `$FD80` | `5FC6310A` |
| 26824-byte resident SYSTEM at `$8400` | `C3B93AE1` |

The stored SYSTEM.BIN also matches `C3B93AE1`. OS-vector/call-gate values retain
their independent source/map references. All temporary application files are
removed after successful return. The previous `VC1EE89D` directory and its
remaining VECCHK.COM/ONE.TXT are also removed during the raw test's cleanup.

## Ordinary shell control

After both diagnostic apps exit and clean up, the unmodified shell completes
one 90-second open-port idle interval and two successive 90-second closed-port
intervals. Each reopen uses the same COM4 settings and 40-ms character pacing
as the earlier failing observer. Each new STATUS command returns its complete
`status $00` result and root prompt. No application or SD operation occurs
during these intervals. The port is closed after the final passing check, with
the board at its root prompt.

Review of the earlier failed `long-idle-console.txt` confirms that the complete
uppercase STATUS command was echoed before lowercase `sta` appeared. Those
three bytes are the beginning of the result, not a partial command echo.
Thus missing received characters alone do not explain that observation. Its
execution point within console output remains unknown; no production timeout
or recovery change is justified solely by the truncated text.

## Low RAM is a per-boot observation

The old probe label `RESET` denotes the first 256 bytes of RAM after ROM is
disabled. It does not establish that the ROM reset vector was overwritten.
Z80 stage0's `memory_reclaim_boot_rom` disables ROM and probes/restores `$2000`;
it does not initialize `$0000-$00FF`. ROM, stage0 and SYSTEM startup clear their
declared BSS regions, not this low page. Its earlier `5DB0B2A8` and current
`C2CC9AE4` therefore are not a valid cross-boot corruption comparison. The
accepted comparisons freeze and verify its value within the same boot.

Initial temporary-observer attempts rejected a valid prompt, used an unsupported
absolute executable path, or compared that low page with the older boot's CRC.
Their logs are retained, but those observer failures are not new board stalls.
The accepted UART/input comparisons above use supported relative launches,
fresh-response checks and same-boot RAM references.

## Evidence and limits

Local receipts are under `output/logs/z80-stability-20261224/`:

- `uart-3f43d6ba026b49bd85aa311bfa4ec3df`: direct UART comparison.
- `pollraw-edd2a80ae88e48bda969c5006dac10f2`: resident-input comparison.
- `shell-7d9397820ed045bc81bfecf0893e6201`: ordinary shell control, transcript,
  timestamped events, controller and success receipt.

Each retains the console transcript, before/after RAM CRCs, three report
snapshots, controller, application source/binary and success receipt. Temporary
build sources and the input variant's guest check are under
`output/experiments/sd-upload-physical-20261224/`.

Application SHA-256 identities:

```text
UARTRAW E13ECD866FA095570D3B52C5DCDBA4DE20C6E6368116BD9120BE04B281ACD906
POLLRAW 6C366699BB8F9BC3C0305A7A12C06CC51173FCD130E9D8521D1BDB6F82AAAB0F
```

These bounded passing runs establish that serial close/reopen alone does not
consistently reproduce the failure, with or without resident input polling.
They do not exonerate those paths under other workloads or establish overall
stability. No failing-state CPU/RAM/reset/clock observation was captured, and
no speculative production fix is applied.

The final requested owner-assisted comparison was a keyboard-only session with
the serial adapter disconnected from the board before power-up: boot, run STATUS, leave
it at the prompt for 10-15 minutes and run STATUS again from the local keyboard.
This comparison checks whether a powered/connected PC adapter is necessary for the observed fault;
a passing interval alone would not establish that the adapter causes it.
The owner's subsequent report is that everything works, with explicit direction
to close this investigation for now. No further board test or update is pending
for this issue.
