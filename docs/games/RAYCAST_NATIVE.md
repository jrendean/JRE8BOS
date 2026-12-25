# RAYCAST combined game and native-helper batch

Historical batch. The user subsequently reported that it looks better. The
[column composition, turning and feedback follow-up](RAYCAST_FEEL.md) is the
current shipping build; hashes and timings below identify this preceding build.

2026-12-08. The user authorized small native helpers, extension only after
positive measurements, and one combined hardware handoff. The first prototype
and foreground redraw have user feedback; this batch is emulator-validated and
awaits physical play feedback. No external engine code, artwork or sounds were
copied. All game rules and public interfaces remain C.

## Selected implementation

| Operation | 65C02 | Z80 |
| --- | --- | --- |
| DATA0 buffer and fill | Native, unindexed MMIO stores | Native, OTIR/bounded fill |
| Address L/M/H writes | Native transport | Native transport |
| Ray grid walk | Native leaf behind C work record | Original inline C |
| Exact `65535 / denominator` | Native, including one-byte divisor path | C |

`app_vera_set_vram_addr` still owns CTRL selection and bank/increment encoding
in common C. Its optional platform leaf only writes the three encoded bytes.
The native grid walk has a private, checked 18-byte C record, no callbacks or
bank switches, and at most 32 steps. The 65C02 reciprocal handles the full
16-bit denominator range, including a specified saturated result for zero.
All 6502 peripheral stores are absolute unindexed; source-buffer indexing is
ordinary RAM access. Z80 OTIR depends on the board's low-byte port decoding.

Two candidates were rejected for default Z80 gameplay: native reciprocal was
slower than the compiler's C implementation, and grid-walk record setup erased
the isolated leaf's advantage for this level's short rays. The latter changed
the measured update from 475.8 to 477.0 ms. The original inline C loop remains
the real game baseline; comparisons do not force C through the new adapter.
The Z80 grid leaf remains an explicit `RAYCAST_GEOMETRY=native-both` experiment;
the rejected reciprocal lives only under tests, outside production sources.

## Measurements

Both emulated CPUs run at 10 MHz with disconnected IRQ inputs. These are
emulator cycle measurements, not physical-board timings. Builds use the same
toolchain/flags, game content and fixture. [Kernel CSV](RAYCAST_NATIVE_KERNELS.csv)
contains the raw probe totals; setup/checksum work is included and the harness
samples completion at 1,000-cycle resolution.

| Probe workload | CPU | C cycles | Native cycles | Default selection |
| --- | --- | ---: | ---: | --- |
| Buffer/fill, 912 VRAM writes | 65C02 | 63,000 | 42,000 | Native |
| Buffer/fill, 912 VRAM writes | Z80 | 183,000 | 58,000 | Native |
| Address writes, same native buffer/fill | 65C02 | 43,000 | 40,000 | Native |
| Address writes, same native buffer/fill | Z80 | 60,000 | 52,000 | Native |
| 1,024 grid walks plus record setup/checksum | 65C02 | 11,736,000 | 3,349,000 | Native after game check |
| 1,024 grid walks plus record setup/checksum | Z80 | 18,829,000 | 8,072,000 | C after game check |
| 2,048 exact reciprocals plus checksum | 65C02 | 1,968,000 | 1,565,000 | Native |
| 2,048 exact reciprocals plus checksum | Z80 | 1,865,000 | 3,658,000 | C |

The game measurement starts after the fixture observes the movement in the
camera, then waits for that update to finish rendering. It includes remaining
simulation/render work; it excludes serial delivery and the initial wait for
the next command sample. It is not an average FPS or full input-to-photon
latency claim. All variants use the current level and renderer.
[Frame CSV](RAYCAST_NATIVE_FRAMES.csv).

| CPU | All C | First buffer/fill helpers only | Final selected helpers |
| --- | ---: | ---: | ---: |
| 65C02 | 390.5 ms | 331.7 ms | **319.3 ms** |
| Z80 | 856.8 ms | 487.6 ms | **475.8 ms** |

Final versus all C saves approximately 18% / 44% of this update's cycles.
The new candidates add approximately 4% / 2% beyond the first transfer helpers.
Read-only call profiling attributes address work to 149,600 -> 98,880 cycles
on 65C02 and 226,880 -> 110,240 on Z80. Selected 65C02 ray work decreases from
718,944 to 666,706 cycles. Profiles include the command wait preceding the
timed update, so bucket totals are not the frame-timer denominator.

## Combined validation

- Both production compilers: original independent ray oracle over 64 x 80
  initial-camera rays, additional rooms/subcell fractions and both door states;
  map/collision/strafe, combat, pickups, door use and gated victory.
- Both CPUs: 2,048 complete native/C grid-record comparisons, including ties,
  exits, unsigned wrap and the step limit. Reciprocal checks cover small
  denominators, 2,048 generated full-range values and boundary/zero cases.
- Transfer/address probes: all 128 KiB of VRAM compared, exactly 912 writes,
  zero/1/255/256 counts, source page crossing and stride 160.
- Actual C/native title and initial-view BMP files match byte for byte on each
  CPU. An unchanged idle view writes zero viewport bytes. Moving/shot probes
  retain opaque gun/crosshair pixels throughout individual DATA0 writes.
- Both shipping guest lifecycles: title/help, key/locked/open-door route and
  help-return map restoration, medkit/HUD, combat and terminal screens,
  simultaneous shot/attacked tone, finite sound, pause/mute/input loss, held
  SNES fire, Q/Ctrl-C, palette/console recovery and two cached bare-name launches.
- Two-second sustained controls at both 80/40-ray settings: 19-20 turns versus
  20 nominal, maximum command queue 1, no dropped commands, release stable.
- Missing menu and corrupt engine fixtures on both CPUs restore the console.
- Default packed rectangle regression and opt-in even-edge rectangle tests
  pass on both compilers; existing pixel-neighbor behavior is preserved.

RAYCAST selects the established byte header decoder on Z80. The installed
SO3 compiler dropped a high-byte load in the union-header BSS-bound comparison,
rejecting a valid menu. The workaround is app-scoped; other auxiliary-module
consumers retain their prior compile profile pending their own gates.

Shipping memory gates: 65C02 COM/data/BSS ends at `$7CB2`, leaving 590 bytes
to the C-stack top, including the required 512-byte reserve. Observed C-stack
use is 189 bytes. Z80 code is 17,586 bytes, below fixed BSS at `$7800`; BSS ends
at `$7B4D`, below `$7E00`. Observed Z80 stack minimum is `$8186`. Low engine
payload/BSS ends at `$25F0` / `$22A2` (65C02/Z80), below `$2600`; do not expand
that reserved window. The 65C02 engine has only 16 bytes of remaining space.

## Reproduction and artifacts

```
make raycast
make test_raycast_guest
powershell -NoProfile -File scripts/test/test_raycast_kernels.ps1
```

The kernel matrix asserts equal checksums and isolated gains for the accepted
leaves, while recording the explicitly rejected Z80 arithmetic experiment.
Full guest tests include module faults. Logs: `output/logs/raycast-final-test.log`,
`raycast-final-profile-<cpu>.log`, `raycast-c-profile-<cpu>.log`,
`raycast-transfer-only-profile-<cpu>.log` and `raycast-kernel-matrix.log`.

For the all-C comparison, build to a separate OUTDIR with
`RAYCAST_TRANSFER=c RAYCAST_GEOMETRY=c RAYCAST_ADDRESS=c RAYCAST_ARITHMETIC=c`.
For transfer-only, keep `RAYCAST_TRANSFER=native` and the other three `c`.
Copy the base staged system into that OUTDIR before `stage_raycast.ps1`.
Set `JRE8BOS_RAYCAST_COST=1` when invoking the guest harness for the bounded
initial-camera movement profile. Do not mix maps/modules from different builds.

[Artifact sizes and SHA-256](RAYCAST_NATIVE_ARTIFACTS.csv) identify the six
shipping files; [source identities](RAYCAST_NATIVE_SOURCES.csv) identify the
game and native-helper implementation used here. Managed emulator SD images
are refreshed. The two archives
`output/releases/RAYCAST-6502-20261208.zip` and
`output/releases/RAYCAST-z80-20261208.zip` each contain the matching GAMES files
and checksums. No ROM, SYSTEM or adapter firmware replacement is needed.

Actual guest captures: [65C02 title](images/raycast-native-6502-title.png),
[door opened](images/raycast-native-6502-door.png),
[Z80 title](images/raycast-native-z80-title.png),
[door opened](images/raycast-native-z80-door.png).

One physical check per board: copy all three matching files into GAMES; start
RAYCAST, recover the key, open the door, collect health after taking damage,
listen for attacked feedback while firing, pause/resume and quit. Observe held
movement and foreground stability during that same play session. Physical sound,
visual refresh and control feel remain unaccepted for this batch; further levels,
mouse look, music and difficulty tuning are separate work.
