# Shared app media services

Initial reusable slice, 2026-11-28. Public C interfaces are grouped by the
optional `src/apps/app_media.h`; each consumer links only the implementations
it needs. GAME uses capabilities, retained input, session cleanup and frame
polling. BASIC and EDIT can bind the same services in later feature slices.
No new OS vectors, loader regions or CPU interrupt wires are introduced.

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
pause and quit. Characters/navigation provide one-step fallback impulses;
serial has no key release. Confirm/pause/quit character requests latch across
the step so a subsequent character cannot erase them. Apps still choose their
own menu mappings, device arbitration and mouse coordinates.

Firmware now emits raw down/up for printable keys and arrows in addition to
the established character/navigation messages. Deploy the matching adapter
firmware for held keyboard controls. On adapter event/RX loss, status `0x7F`,
device 0, low `0x01`, high 0 clears retained state. Relative events cannot be
recovered; apps should pause/release controls after host-reported input loss or
disconnect by calling reset. Older firmware cannot report this condition.

## Frame polling

`app_frame_wait(budget, checkpoint)` returns OK, TIMEOUT or ABORTED. It clears
only VSYNC's W1C bit, reads status at most `budget` times and never changes IEN.
Budget is polls, not milliseconds. A noninteractive caller may pass its abort
checkpoint; interactive apps pass null and retain their own event ownership.
GAME uses polling when it advances and its previous bounded demo delay on
timeout. A finished game must choose a measured timeout/fallback policy rather
than treating that demo delay as a guaranteed simulation clock.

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
PCM, sequencing/music and hardware audio acceptance remain separate work.

## Sources and checks

Link the matching `app_input_state.c`, `app_capabilities.c`, `app_frame.c`,
`app_graphics_session.c`, `app_vera_audio.c` and existing VERA/control helpers.
Serial diagnostics additionally use `app_serial_debug.c` and the private
`app_platform_serial.c` backend. No umbrella object forces all services resident.

`make test_media` runs shared behavior with cc65/sim65 and production Z80 code:
held/released input, edges, overflow reset, saturating deltas, guarded ranges,
stalled VERA read increment, viewport/palette restoration, idempotent cleanup,
PSG argument guards, bounded frame waits and UART-only debug timeout. Register
tests cover both serial backends. `make test_control` exercises GAME with these
services. Physical checks remain required; emulated clocks do not prove bus timing.
