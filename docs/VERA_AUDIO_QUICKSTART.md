# VERA audio: LM324AN, +5 V, powered speakers

**2026-12-02 update:** the user confirms audible left and right VERA outputs through the LM324 on both 6502 and Z80. One amplifier circuit is shared between systems, so further checks can run sequentially. This confirms both hardware output paths; the earlier Z80 normal/error/Ctrl-C/recovery acceptance remains recorded, while the matching 6502 cleanup checks have not yet been explicitly reported. Resume the remaining audio audit after the current BASIC math/graphics batches.


**Amplifier bring-up complete, 2026-11-30:** the user reports both channels
working after correcting a likely bad connection. Normal completion, error,
Ctrl-C mute and recovery are accepted on Z80. Repeat the audio checks on 6502;
that separate acceptance remains open.

This is the final stereo hookup. Earlier diagnosis and scope instructions are
in [VERA_AUDIO_BRINGUP.md](VERA_AUDIO_BRINGUP.md).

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
[scope procedure](VERA_AUDIO_BRINGUP.md#scope-checks) from VERA output through
the input capacitor, amplifier and output capacitor to the speaker jack.
The second-channel fault during bring-up was reported resolved after a likely
bad connection; no failed speaker or IC was established.

## 5. Check BASIC's sound cleanup on each CPU

Run `basic`, then enter:

```basic
10 SOUND 0,1181,24:FRAME 30
20 FRAME 60:FRAME 60
30 END
RUN
```

Expect a tone, then silence. FRAME accepts 1..60 per statement.

1. Replace line 20 with `20 PRINT 1/0`, then RUN: expect an error and silence.
2. Replace it with `20 GOTO 20`, then RUN. Press Ctrl-C while the tone plays:
   expect Break and silence.
3. Restore `20 FRAME 60:FRAME 60` and RUN to confirm recovery.
4. Type `BYE` at Ready to return to the shell.

Z80 passes these checks. Record the same results on 6502 in the
[release checklist](basic/BASIC_RELEASE_CHECKLIST.md). For an explicit MUTE check,
insert `25 MUTE` before a normal RUN.
