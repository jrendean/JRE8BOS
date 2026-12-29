# VERA audio: LM324AN, +5 V, powered speakers

**2026-12-02 update:** the user confirms left/right VERA output through the shared LM324 on both CPUs, utility normal/Ctrl-C stopping, and BASIC normal END, error mute, Ctrl-C mute and successful recovery on both systems. Amplifier bring-up and BASIC audible cleanup acceptance are complete. Remaining shared sound features are separate work.


**Amplifier bring-up complete, 2026-11-30:** the user reports both channels
working after correcting a likely bad connection. Normal completion, error,
Ctrl-C mute and recovery are accepted on Z80. Both CPU audio paths and BASIC cleanup are now accepted (2026-12-02).

This is the final stereo hookup. Earlier diagnosis and scope instructions are
in [VERA_AUDIO_BRINGUP.md](../completed/audio/VERA_AUDIO_BRINGUP.md).

## Parts

- LM324AN DIP-14, +5 V supply and powered-speaker line input.
- Resistors: 15k x1, 10k x1, 47k x4, 100 ohms x2.
- Capacitors: 100nF ceramic x2, 10uF electrolytic x2,
  1uF nonpolar x2 and 2.2uF nonpolar x2.
- The board's identified analog audio L, R and GND. Connector positions must
  come from the actual VeraX board labels.

## 1. Power, reference and feedback

Wire with power off. The DIP-14 pin numbers below are viewed from above,
notch at the top; pin 1 is upper left. See the
[TI pinout, page 3](https://www.ti.com/lit/ds/symlink/lm324.pdf).

| Connection | Wiring |
| --- | --- |
| Supply | Pin 4 to +5 V; pin 11 to GND |
| Supply bypass | 100nF and 10uF from +5 V to GND, close to the chip; electrolytic positive to +5 V |
| VREF divider | +5 V through 15k to VREF; VREF through 10k to GND |
| VREF bypass | 100nF and 10uF from VREF to GND; electrolytic positive to VREF |
| Left feedback | Pin 1 directly to pin 2 |
| Right feedback | Pin 7 directly to pin 6 |
| Unused amplifiers | Pin 8 to 9, pin 13 to 14; pins 10 and 12 to VREF |

**VREF is approximately 2 V and is separate from GND.** Connect supply return,
VERA ground and speaker-jack sleeve together at GND. Do not wire outputs 8 or
14 directly to GND or VREF.

## 2. Stereo signal wiring

| Path | Left | Right |
| --- | --- | --- |
| Input | VERA analog L through 1uF nonpolar to pin 3 | VERA analog R through 1uF nonpolar to pin 5 |
| Input bias | 47k from pin 3 to VREF | 47k from pin 5 to VREF |
| Output | Pin 1 through 2.2uF nonpolar, then 100 ohms, to jack tip | Pin 7 through 2.2uF nonpolar, then 100 ohms, to jack ring |
| Output DC return | 47k from jack tip to GND | 47k from jack ring to GND |

If upgrading the earlier one-channel setup, **remove the direct pin-5-to-VREF
jumper** and the connection duplicating channel A into both speaker inputs.
Pins 3 and 5 connect to VREF through their 47k resistors, not direct wires.
Keep VERA L/R separate and keep amplifier outputs 1/7 separate.

With the tone stopped, measure relative to GND:

| Point | Expected DC |
| --- | --- |
| Pin 4 | About +5 V |
| Pin 11 | 0 V |
| VREF and amplifier inputs/outputs | Near +2 V |
| Jack tip and ring, after coupling capacitors | Near 0 V |

These are expected readings, not recorded measurements from the user's circuit.

## 3. Tone and routing checks

Start with powered-speaker volume low. From the SD root:

```text
utils\vera psg test pulse left
utils\vera psg test pulse right
utils\vera psg test
utils\vera psg stop
```

Each TEST plays roughly 440 Hz for two seconds, then stops. The first two
select individual outputs; the third selects both. Optional noise test:
`utils\vera psg test noise both`.

For a continuous tone, use `utils\vera psg tone 1181 32`; it returns to the
shell and keeps playing until `utils\vera psg stop`. The frequency argument
is a raw word, not Hz.

## 4. If a channel is silent

Check connections and compare against the working side. Follow the
[scope procedure](../completed/audio/VERA_AUDIO_BRINGUP.md#scope-checks) from VERA output through
the input capacitor, amplifier and output capacitor to the speaker jack.
The second-channel fault during bring-up was reported resolved after a likely
bad connection; no failed speaker or IC was established.

## 5. Accepted BASIC cleanup checks

Both systems passed these checks by user report (2026-12-02). This records
acceptance; it is not a request to repeat them after unrelated changes. One
shared amp is sufficient to check systems sequentially.

The files in output/sd/<cpu>/BASIC provide paste-free checks:

```text
BASIC BASIC/TESTS/AUDIOEND.BAS
BASIC BASIC/TESTS/AUDIOERR.BAS
BASIC BASIC/TESTS/AUDIOBRK.BAS
BASIC BASIC/TESTS/AUDIOEND.BAS
```

AUDIOEND plays a short tone and ends in silence. AUDIOERR intentionally raises
Division by zero in line 30 and must stop the tone. AUDIOBRK holds a tone until
Ctrl-C; it must report Break and stop. The final normal run confirms recovery.
These exact files also pass automated register/mute checks on both CPU targets.
