# Host controller bindings

The system panel's **Input > Controller keys and buttons** dialog configures
each SNES action for the active CPU profile. Keyboard mode must select a SNES
port before bound keys are consumed; PS/2 mode passes ordinary keyboard input
through the existing adapter translation. All four XInput slots use the active
profile's physical-button map. Left-stick directions join the corresponding
physical D-pad inputs before mapping.

Defaults preserve the original layout: arrows, Z/X, A/S, Q/W, Enter and right
Shift; XInput maps by physical position. Choose **Unassigned** to disable an
action or **Defaults** to restore the original map. Left/right modifiers have
distinct host key IDs. Alt+F4 retains its normal Windows close action. A key or
physical button can bind to only one action; unassigned controls may repeat.
Applying a mapping releases old input and clears held keyboard-pad keys.
Focus loss and physical-controller disconnect also release guest buttons.

Mappings persist independently per CPU in the existing settings file. The
optional INI keys are `PadKey<Action>` (Win32 virtual-key ID, zero unassigned)
and `PadButton<Action>` (one physical SNES-layout bit, zero unassigned), where
Action is B/Y/Select/Start/Up/Down/Left/Right/A/X/L/R. Out-of-range, duplicate
or non-single-bit mappings recover to the complete defaults on load. Invalid
drafts cannot replace an existing settings file. User-facing editing should
normally use the dialog rather than these numeric keys.

`src/frontend/bindings.c` owns validation and mask construction, without Windows
dependencies. Tests cover all 4096 default button combinations, remapping,
unassigned controls, repeated keys, releases and malformed mappings. Native
settings tests cover independent CPU persistence and failure retention. Local
MSVC/GCC/Clang and both-guest desktop evidence is under
`output/logs/emulator-finish/bindings-*`.

This is host packet input, not AVR firmware or PS/2 electrical emulation. HID/
DirectInput, additional keyboard layouts, actual firmware execution and physical
controller validation remain separate work. Replay records the resulting input
events, not host configuration; mappings are outside hardware snapshots.
