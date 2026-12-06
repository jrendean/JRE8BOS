# 6502 VERA Transfer Investigation

Archived accepted transfer investigation. Intermediate diagnostic requests below are historical, and conditional steps do not request another hardware run. Broader firmware/SPI and retained banked-loading questions remain in [the active backlog](../../NEXT_WORK.md). The current game guide is [here](../../games/GAME_DEVELOPMENT.md).

Date: 2026-11-15. Status: GAME and verification accepted on both physical CPUs
following user testing. The source retains the 6502 MMIO store hardening,
explicit-address read helper, and Z80 field-bit comparison workaround. This
reference preserves the measured evidence; the precise electrical cause of the
6502 transfer fault and Z80 read-increment behavior remains unproven. The earlier
6502 banked-loader stall is separate work.

## Observed Failure

Z80 loads/displays/exits the demo. Both hosts now load and restore the console,
but 6502 shows shifted columns and no visible moving sprite. On a reported
`W65C02S6TPG-14`, demo 4 fails before entering graphics mode:

```text
Loading /GAMES/VBITMAP.BIN... VRAM mismatch at $010000 expected $00 got $E3 (verification failed)
GAME: returned to text console
```

This demonstrates a readback mismatch in the transfer/address path. It does not
by itself establish whether writes, address setup/increment, readback, or board
timing is responsible. The source byte was read as `$00`; rendered bitmap
geometry and keyboard handling have not yet been exercised by this run.

## Compiler Evidence And Candidate Change

With the installed cc65 `--cpu 65C02 -Os`, the app expression
`MMIO8(0xFE60 + reg) = value` compiled to `STA $FE60,X`. The resident driver's
runtime-valued base compiled to `STA (ptr1)`. The byte returned by a VERA data
port read has an address-counter side effect, so emitted addressing modes must
be reviewed at the bus level rather than only as C memory assignments.

The app VERA and block/diagnostic transports now keep the 16-bit MMIO base in a
volatile object so the C compiler emits the same unindexed indirect store as
the resident backend. Public C interfaces and Z80 transport are unchanged.
No handwritten assembly or hardware decode change was introduced.

Do not generalize the indexed-store dummy-read explanation to every CPU:
[MAME's W65C02S cycle model](https://github.com/mamedev/mame/blob/master/src/devices/cpu/m6502/ow65c02s.lst)
uses an instruction-stream read for `sta_s_abx`, unlike the target-address read
in its [NMOS model](https://github.com/mamedev/mame/blob/master/src/devices/cpu/m6502/om6502.lst).
The [WDC data sheet](https://www.westerndesigncenter.com/wdc/documentation/w65c02s.pdf)
also distinguishes addressing-cycle behavior. The reported part is W65C02S,
so an extra DATA0 read is a hypothesis, not an established root cause. Matching
the working resident transport is a conservative candidate pending hardware
readback and, if needed, actual bus captures.

## Demo 5 Verification

Run `GAMES/GAME /verify` after copying the rebuilt SD files and rebooting. The
current banner is `GAME: bitmap/sprite/input demo`; numbered banners below refer
to historical investigation builds. Asset format is unchanged from demo 4.

1. Verify the programmed address and increment flags before writing each chunk.
2. Read the address counter after the upload; it should advance by exactly the
   number of bytes written. A 512-byte upload at `$10000` must end at `$10200`.
3. Rewind and compare each byte against the source buffer.
4. After all assets pass, check display and sprite registers as in demo 4.

The three failure classes are address/increment setup failure, write-counter
mismatch (with expected/actual addresses), and byte mismatch (with expected/
actual data). Do not disable verification or change bitmap geometry to conceal
a transfer failure. A successful counter check still does not prove data or
readback correctness; all checks and the physical picture must pass.

## Host Evidence And Remaining Work

- `make test_control` compiles the actual 6502 app backends, checks for the
  intended unindexed store and rejects indexed MMIO stores, then links that
  emitted code into register-address/value tests under sim65.
- The code-generation guard rejects the saved old backend and accepts the new
  one. This is a compiler regression check, not a physical CPU bus trace.
- Game tests model address setup faults, unexpected extra counter advancement,
  bad data, mode/sprite register faults, movement, and cleanup.
- Both CPU app builds and memory guards must pass. The resident images are
  unchanged; the additional app transport costs leave 6502 COPY/MOVE margins
  at 577/542 bytes, above the required 512-byte minimum.
- [x] User reports demo 5 working visually on the reported W65C02S.
- [x] User confirms normal GAME works on both CPUs and `/verify` works on 6502.
- [x] Z80 demo 7 confirms explicit-address readback passes all three assets.
- [x] User confirms Z80 mode/sprite verification works after the field-bit mask fix.
- [ ] If the mismatch persists, distinguish register/address readback from data
  transfer and compare fixed-address DATA0 access with the runtime-pointer path.
  Use measured access traces before attributing a fault to CPU dummy reads,
  decode timing, or the VERA module.
- [ ] Investigate the earlier 6502 banked-loading stall independently; this
  app-only transport change does not validate or repair that resident path.

## Z80 Follow-up

Demo 6 preserves the mismatch's expected/actual values before any console calls,
captures the streaming read counter, and rereads that address with increment off.
An incorrect counter implicates sequential addressing; a correct addressed reread
with an incorrect streaming result distinguishes the two access paths. If both
reads are wrong, upload and physical readback still need independent checks.
Do not treat this diagnostic release as a confirmed repair.

Hardware follow-up confirms normal GAME works on both CPUs and `/verify` works
on 6502. Z80 demo 6 reports a read counter stuck at `$010000` instead of
`$0100A1`; its explicitly addressed reread at `$0100A0` correctly returns `$01`.
This isolates that mismatch to sequential readback rather than an incorrect
uploaded byte. It does not establish the electrical or VERA firmware cause.

Demo 7 adds shared `app_vera_read_vram_byte(address)`, setting each read address
with increment off. Asset verification, palette snapshots and sprite attribute
checks all use it on both CPUs. The working upload path is unchanged. Explicit
address programming slows verification. Z80 hardware now confirms bitmap,
sprite-image and palette readback all pass; the later mode check exposed the
separate compiler problem below.

`make test_control` now runs all seventeen game scenarios as Z80 machine code in
z88dk-ticks using the production compiler/optimizer, actual app register backend,
and C fakes for fastcall port access and VERA. Data begins with 160 zero bytes,
then varying nonzero values, to avoid hiding an all-zero transfer. These checks
cover C behavior and argument packing; the modeled ports do not test the existing
IN/OUT assembly, electrical timing, or real VERA behavior.
The read-counter-stall case disables DATA0 read advancement throughout the VERA
model and now requires full asset/mode/sprite verification to succeed. A separate
palette test checks a 512-byte varying palette snapshot/restore with stalled
reads; genuine data-corruption tests must still fail.

## Z80 Field-Bit Comparison

Z80 demo 7 proceeds past asset readback, then prints
`Verify: reg/sprite-byte $09 expected $51 got $D1`. Only the read-only field bit
differs. The C code already contained `if (regs[i] == 9) actual &= 0x7F`, but
the generated optimized code at `$2ED9` loads `actual` and executes `AND $7F`
without storing it. The comparison at `$2EED` reloads the original stack byte.
Thus the existing source-level mask has no effect in that binary.

The new `field-bit` device-model scenario reproduces this failure with the
production Z80 compiler/optimizer (scenario 15, assertion line 211). Demo 8 applies
a constant register-mask table directly in the comparison and retains the raw
byte for failure reporting. Both CPU compilers
pass the field-bit case and a separate `video-mismatch` case that must reject an
incorrect writable bit. This is a C workaround; no assembly or optimizer flags
were changed. The user subsequently confirmed the Z80 fix works on hardware.
