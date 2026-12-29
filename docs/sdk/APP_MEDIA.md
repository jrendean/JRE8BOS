# Shared app media services

Initial reusable slice, 2026-11-28; status reviewed 2026-11-29. Public C interfaces are grouped by the
optional `src/apps/common/app_media.h`; each consumer links only the implementations
it needs. GAME uses capabilities, retained input, session cleanup and frame
polling. BASIC consumes the same capabilities, retained input, frame clock,
graphics ownership and PSG services through its private format-17 device overlay.
The shared bitmap primitives provide checked pixel, line, circle and clear
operations. See basic/BASIC_REFERENCE.md for BASIC binding semantics; EDIT remains
a later consumer.
VI already uses shared text-buffer/terminal/file services; its initial scope
is accepted. Bounded bitmap text now shares one renderer between BASIC TEXT
and the C TEXTDEMO consumer. Graphical PRINT/LOCATE, explicit bitmap scrolling and four sprite image resources are implemented and hardware-accepted on both CPUs. The [timed PSG effect core](../completed/PSG_EFFECTS.md) now has both-compiler tests; BASIC/native consumers and all four focused hardware checks are accepted on both CPUs (2026-12-03). Further resource formats remain future slices.
No new OS vectors, loader regions or CPU interrupt wires are introduced.

## Sprite resource loading

`app_sprite_load_16(path,address,scratch,checkpoint)` is shared by BASIC SPRLOAD
and GAME's normal sprite load; GAME /verify retains its byte/read-counter checks.
Link app_sprite_load.c, the VERA transport and platform backend. Defining
APP_VERA_TRANSFER_ONLY when compiling app_vera_gfx.c selects only address/read/
write functions for consumers that do not need display/session implementations.

The file must contain exactly 128 raw bytes for a 16x16 4bpp sprite. The
destination must be 32-byte aligned in $1C040..$1F940: this excludes bitmap,
console map/font/cursor and PSG/palette/attribute storage. Supply at least 64
bytes of flat scratch; it must remain visible during resident file operations.
The caller owns the graphics lease and must enable the sprite only on success.
Visibility belongs to the caller; the loader does not hide or enable any sprite. It accepts short reads,
checks EOF/oversize, closes every successfully opened handle, and checks the
optional cancellation callback between reads. Return is 1 on success, 0 on
range/I/O/cancellation failure. Failure may leave partial image bytes.

BASIC owns four 128-byte images at $1D000..$1D1FF, uses palette bank zero and SPRITE x,y[,visible[,slot[,image]]]. Four logical instances map to hardware 0,2,3,4, preserving cursor slot 1. SPRLOAD hides all leased instances before replacing a resource.
SCREEN 0, completion, error and Ctrl-C use the existing session cleanup. See
basic/BASIC_REFERENCE.md and SPRITE.BAS for syntax, limits and hardware steps.
Sprite-loader tests run with both compilers through make test_media; GAME's
shared-loader path is covered by make test_control. The user confirms the sprite demo, cancellation/restart and GAME loader work on both physical systems (2026-11-29).

## Bitmap text

`app_platform_vera_write_span(data,count)` is an optional app-linked DATA0 buffer
transport, paired with `app_platform_vera_fill_span`. Link
`app_platform_vera_write_span.c`; count is 0..255 and zero does not dereference
the source. The caller owns the VRAM address/increment and must keep source
memory visible. RAYCAST uses a 144-byte column with stride 160; this replaces
repeated address setups without changing SDK display policy. Its focused test
checks both compilers, zero/max counts and unindexed 6502 MMIO code generation.

RAYCAST can instead link `vera_write_span_6502.s` / `vera_write_span_z80.asm`,
which implement the same buffer/fill C interfaces. Count zero remains a no-op;
the Z80 OTIR backend relies on the board decoding the low eight I/O address bits.
`APP_VERA_NATIVE_ADDRESS` lets `app_vera_set_vram_addr` send its already-encoded
L/M/H bytes through `app_platform_vera_write_address(low,high)`. Link the CPU's
`vera_address` leaf, or the C reference `app_platform_vera_address.c`. CTRL
selection, bank/increment masking and display policy remain in common C.
These are app-linked choices, with no resident ABI change or global SDK switch.
[Measured selection and equivalence tests](../games/RAYCAST_NATIVE.md).

`app_platform_vera_write_regs8(pairs)` is an optional app-linked transport for
exactly eight register/value pairs (16 bytes), using register indices 0..15.
The caller owns ordering, CTRL selection, register values and source visibility;
the helper has no callbacks and does not modify the source. Link the portable
`app_platform_vera_regs8.c`, Z80 `vera_regs8_z80.asm`, or the optional packet
entry in 65C02 `vera_registers_6502.s` (`APP_VERA_REGS8_NATIVE`). The Z80 backend
decodes the low eight I/O address bits and preserves IX/IY; the 65C02 backend
uses unindexed indirect MMIO stores and caller-clobbered zero-page scratch.
RAYCAST constructs both address-port sequences in shared C. Constant packet
fields remain unchanged; mutable address/increment fields are assigned or reset
before use, including cached COM launches.
Its full/half native/reference probes check all VRAM guards and DATA1 restoration.

`app_platform_vera_read_irq()` and `app_platform_vera_write_irq(mask)` transport
ISR register 7 only. C owns bit tests, acknowledgement masks and timing/audio
policy. The helpers do not select CTRL or alter either address. Portable C,
Z80 `vera_irq_z80.asm`, and the optional status entries in 65C02
`vera_registers_6502.s` (`APP_VERA_IRQ_NATIVE`) share this contract. The 65C02
stores are absolute and unindexed. [Combined measurements and validation](../games/RAYCAST_PORTABLE_BATCH.md).

Small consumers may define `APP_BITMAP_EVEN_RECT` to reject odd x/width and omit
pixel-edge reads, and `APP_BITMAP_NO_PIXEL` when they never call the pixel API.
Default rectangle bounds, neighboring pixels and cancellation remain unchanged.

Link `app_bitmap_text.c` and the existing VERA platform transport. The C interface
is `app_bitmap_text(cursor, bytes, length, checkpoint)`; initialize the cursor's
x/y (0..39/0..29), foreground/background (0..15). The caller must already own
the shared 320x240 bitmap at $10000 through a graphics session. The renderer
reads the existing 8x8 font at $F000, explicitly addressing each font byte to
support the physical stalled-read path; it never replaces font or palette.

Rendering is opaque and length counted, including NUL/high-byte glyphs. CR
returns to column zero, LF starts the next row; wrap at column 40, clip after
row 29, no scroll. Cursor advances across calls; y=30 means finished/clipped
and must not be passed again. Returns 1 on success/clipping and 0 for invalid
arguments or cancellation. An optional checkpoint runs before each character;
nonzero cancels with any earlier glyphs retained. The caller owns cleanup.

`GAMES\TEXTDEMO` is the C consumer; `BASIC BASIC\DEMOS\TEXT.BAS` uses the same renderer.
Wait for white/yellow labels on blue. Press Q to return; the C demo also accepts
Esc, and both accept Ctrl-C. Both-compiler renderer and both-CPU guest checks
cover glyph bytes, colors, clipping, preserved font/palette and shell cleanup.
The user reports all supplied hardware smoke steps worked (2026-11-29).
Graphical PRINT/LOCATE and explicit SCROLL are implemented and hardware-accepted
on both CPUs; see the [BASIC reference](../basic/BASIC_REFERENCE.md).

The implemented input slice routes GAME movement through the shared action mapper.
It includes a reusable bounded coordinate helper and explicit input-loss reporting;
mouse motion/wheel now exercise the same state interface as keyboard and SNES.

## Capabilities

`app_capabilities_default()` returns declarations for the current 6502/Z80
board wiring: VERA, two UART-controlled LEDs, LCD interface, four adapter SNES
ports and data banks. These are not successful attachment probes. LCD geometry
and VERA major version are zero/unknown. A caller can supply its own descriptor
for a different board or missing devices. Never infer FX or audible PSG from
the declared VERA/PSG bits. Unknown host profiles declare no hardware.

## Retained input and actions

Initialize `app_input_state_t` with `app_input_reset`. Begin each simulation step
with `app_input_begin_frame`, then call `app_input_apply` for each event already
polled by the app. No helper starts a second input consumer. Bound draining
(GAME uses eight events per iteration); inspect Ctrl-C before app-specific
filtering. Continue dispatching raw characters to editor/text consumers: the
state records the last character/navigation value, not a text-input queue.

Normal and E0 set-2 key states, four SNES states/pressed/released masks, mouse
buttons/edges, signed X/Y and wheel deltas are retained. Relative accumulators
saturate to -32767..32767 identically on both compilers. Frame reset clears
deltas/edges/character impulses, retaining held keys/buttons/controllers.
`known_ports` means a state was observed, not confirmed controller presence.

`app_input_actions` supplies WASD/arrows/SNES directional actions, confirm,
pause and quit. Directional raw presses and character/navigation impulses latch
across the step, so a short down/up pair or later unrelated character cannot
erase a tap. Held keys continue on subsequent steps; serial has no key release.
Confirm/pause/quit character requests also latch across the step. Apps still choose their
own menu mappings, device arbitration and mouse coordinates.

Firmware now emits raw down/up for printable keys and arrows in addition to
the established character/navigation messages. Deploy the matching adapter
firmware for held keyboard controls. On adapter event/RX loss, status `0x7F`,
device 0, low `0x01`, high 0 clears retained state. Relative events cannot be
recovered; apps should pause/release controls after host-reported input loss or
disconnect by calling reset. Older firmware cannot report this condition.

`input_lost` is set for the remainder of the current step when device-0 loss
status clears retained state; frame reset clears the flag. Unrelated status
messages do not reset controls. Consumers may pause or discard the remainder
of their event budget on loss (GAME defers it to the next step).

`app_input_move_axis(position,delta,maximum)` clamps a coordinate to the range
0..maximum, handling signed 16-bit deltas including -32768 without signed
overflow or unsigned wrap. An out-of-range starting coordinate is clamped
before applying the delta. It is usable by game sprites and editor pointers.

GAME's demonstration policy is four pixels per step for shared digital
directions, with raw held WASD/arrows/SNES plus serial character/navigation
impulses. Multiple same-direction character messages in one step collapse to
one movement impulse; text consumers still dispatch every original event.
If the step contains mouse motion or wheel deltas, pointer input owns movement
for that step. Mouse X moves horizontally, PS/2 Y is inverted for screen
coordinates and each positive wheel unit moves down four pixels (negative up).
Wheel scaling uses repeated bounded additions rather than overflowing a narrow
integer multiplication. Q/Escape/Select quit; Start retains its existing demo
exit meaning. This is not a universal device-arbitration rule for future apps.

## Frame polling

`app_frame_wait(budget, checkpoint)` returns OK, TIMEOUT or ABORTED. It clears
only VSYNC's W1C bit, reads status at most `budget` times and never changes IEN.
Budget is polls, not milliseconds. A noninteractive caller may pass its abort
checkpoint. An interactive app may pass its own event dispatcher, preserving
one event consumer; it must not use an abort-only helper that discards events.
GAME begins its input step before waiting and services input in the checkpoint,
with at most eight events and 4,096 status polls per step. It updates the sprite
as soon as the wait finishes, without a second event-drain batch. A slow adapter
read can itself span VSYNC; queued mouse motion then appears in intermediate
sprite updates rather than waiting for eight expensive reads. Timeout advances
one demo step without the former extra busy delay. This is a bounded fallback,
not a measured real-time clock for a finished game.

## Graphics ownership and cleanup

Zero-initialize `app_graphics_session_t`, capture before the first asset/palette
mutation and restore on every exit. Repeated capture is rejected; restore is
idempotent. The caller grants exclusive display ownership and leases sprite 0.
The helper saves palette/display/viewport, hides sprite 0, optionally stops all
PSG channels if explicitly owned, restores the viewport and shell text geometry,
and clears the console. It does not implement nested sessions or save every
sprite's attributes, arbitrary font replacements or overwritten screen data.

Check asset ranges with `app_graphics_asset_range` before upload. It protects
the full console map `$00000-$03FFF`, CP437 font `$0F000-$0F7FF`, shell cursor
image `$1C020-$1C03F` and PSG/palette/sprite control regions from general assets.
Palette uploads and owned sprite/audio controls use their dedicated APIs.
Keeping font/cursor data intact avoids a large backup allocation. Additional
private sprites/resources must be released by their owner before restoration.

While graphics is displayed, do not call mirrored console output. Restore
before normal error printing. `app_serial_debug_write(text,budget)` provides
an explicit UART-only optional diagnostic route: it polls at most the supplied
total budget and may return false after partial output. It never touches VERA
or changes resident console routing. Normal input continues through OS events.
It assumes the boot-initialized UART with DLAB clear, as do current UART apps.

## Audio

`app_vera_psg_set` validates channel 0..15, volume 0..63 and stereo route bits,
mutes the channel before updating raw frequency/waveform, then applies volume.
`app_vera_psg_stop_all` is explicit cleanup for an app owning all PSG channels.
The finite [PSG sequencer core](../completed/PSG_EFFECTS.md) is implemented; BASIC/native integration is implemented with focused emulator validation; physical effect acceptance is complete on both CPUs (2026-12-03). Initial stereo and BASIC audio cleanup are hardware-accepted on both CPUs. PCM/music and acceptance of new effect consumers remain separate work.

## Sources and checks

Physical feedback, 2026-11-28: user reports GAME controls work overall on both
6502 and Z80. Mouse movement is somewhat choppy; single keyboard presses respond
better on 6502 than Z80. Functional acceptance is recorded with responsiveness
follow-ups in WORK_STATUS.md; no timing cause has been established.

The subsequent software follow-up preserves short directional taps and polls
input during the frame wait, removing post-wait batching and the extra timeout
delay. Both-compiler regressions cover down/up/unrelated-character bursts,
events and Ctrl-C during a wait, missing VSYNC and slow adapter reads spanning
VSYNC. User reports the revised build seems better, 2026-11-28, and accepts
the current milestone with further responsiveness tuning deferred.

Additional both-compiler cases cover complete GAME mouse/wheel paths, pointer
bounds, raw down+character pairing, held-key release, input loss and wrong-device
characters. Guest acceptance injects the same events through the real OS event
route; emulator device implementation remains unchanged.

Link `app_input_state.c` for raw retained state and `app_input_actions.c` when
action mapping or bounded-axis movement is needed. Object upload is optional
in `app_vera_assets.c`; ordinary graphics users do not link its transfer buffer.
Link the matching `app_capabilities.c`, `app_frame.c`,
`app_graphics_session.c`, `app_vera_audio.c` and existing VERA/control helpers.
Serial diagnostics additionally use `app_serial_debug.c` and the private
`app_platform_serial.c` backend. No umbrella object forces all services resident.

`make test_media` runs shared behavior with cc65/sim65 and production Z80 code:
held/released input, edges, overflow reset, saturating deltas, guarded ranges,
stalled VERA read increment, viewport/palette restoration, idempotent cleanup,
PSG argument guards, bounded frame waits and UART-only debug timeout. Register
tests cover both serial backends. `make test_control` exercises GAME with these
services. Physical checks remain required; emulated clocks do not prove bus timing.
