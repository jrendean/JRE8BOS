# VERA Audio Bring-up

**Build guide:** the user confirmed LM324AN DIP-14, +5 V and powered speakers
on 2026-11-29. Start with the [one-channel hookup](VERA_AUDIO_QUICKSTART.md),
then add stereo after the voltage and tone checks pass. This document retains
the earlier diagnosis and full stereo wiring reference.

Status: software audit and diagnostic implementation, 2026-11-16. Host tests
and both CPU builds pass. Audible output, actual supply measurements and circuit
corrections still need hardware confirmation.

User update, 2026-11-29: the alternate amplifier circuit still needs to be built
and VERA PSG still needs its physical test. Keep this hardware milestone open.
Shared PSG/BASIC bindings and automated register/cleanup checks do not establish
audible output. Build and verify the intended amplifier supply/biasing, then
run the known-tone procedure below and record each CPU's result.

## Hardware Report And First Finding

The user has a VeraX, a multimeter, scope and powered speakers. The amplifier
was based on page 3 of the supplied `OtterX Schematics - Sirius PCB.pdf`, using
TL074ACN. The reported supply is believed to be +5 V on pin 4 and GND on pin 11;
it has not yet been confirmed by a meter reading.

Supply follow-up: the user has a single-output bench supply, might have access
to ATX power, and prefers to keep the board on +5 V. The preferred next experiment
is therefore the biased +5 V LM324AN line buffer below, using powered speakers.
Do not assume the bench outputs can supply both rails or substitute an LM324
into the grounded Sirius mixer without changing its signal biasing.

The inspected Sirius audio page uses **+12 V on pin 4 and -12 V on pin 11**,
with circuit ground separate from the negative rail. Its inverting mixers have
their non-inverting inputs at ground and need negative output headroom. +5 V/GND
does not reproduce this circuit. ST's older TL074 specification gives a 6-36 V
total operating supply range, so +5 V is also below that part's specified range.
This is a likely hardware explanation, not a measured proof that the VERA output
or software is otherwise correct. Do not apply newer TL074H specifications to an
older TL074ACN without checking its manufacturer/datasheet.

The reported VERA version bytes are `56 30 9C 01`. The exact VeraX analog
connector pin numbers remain unconfirmed. Use the actual board's labeled analog audio L/R and GND; do not infer
connector positions from another VERA revision.

## Short Software/Scope Check

Copy the rebuilt `UTILS/VERA.COM` from the appropriate CPU SD tree. ROM and
SYSTEM do not change. From the root directory:

```text
utils\vera psg status
utils\vera psg test
```

The test silences all PSG channels, plays channel 0 on both outputs at volume 32,
and then silences all PSG channels again. Pulse frequency word `$049D` produces
about 439.96 Hz with a 25 MHz VERA clock. Expected channel bytes are:

| Address | Meaning | Byte |
| --- | --- | --- |
| `$1F9C0` | Frequency low | `$9D` |
| `$1F9C1` | Frequency high | `$04` |
| `$1F9C2` | Both outputs, volume 32 | `$E0` |
| `$1F9C3` | Pulse, nominal 50% duty | `$3F` |

It runs for 120 video frames, nominally two seconds. Ctrl-C, a mirror mismatch,
or a finite missing-VSYNC poll limit all lead through stop-all cleanup. Duration
depends on video timing and CPU polling; this is not a calibrated wall clock.
The test consumes only the VSYNC status bit and does not enable interrupts or
acknowledge other interrupt flags. It changes no video geometry, SD or PCM
registers. The reference RTL latches VSYNC independently of IRQ enables.

Optional follow-ups, only as needed:

```text
utils\vera psg test pulse left
utils\vera psg test pulse right
utils\vera psg test noise both
utils\vera psg stop
```

Noise uses word `$0800`, volume 32, waveform `$C0`; both-output bytes are
`00 08 E0 C0`. Compare each side separately if only one channel works.

`status` reports version bytes if the core supports the version register and
explicitly addressed channel-0 VRAM mirror bytes. The original VERA register
area is write-only with VRAM behind it: mirror agreement confirms host writes,
not operation of the sound engine, DAC, amplifier or speakers. Z80 reads set each
address explicitly because this system's DATA0 reads did not auto-increment.

Legacy `psg tone rawfreq volume` and `psg noise volume` intentionally remain
continuous until `psg stop`; they return to the shell and are not Ctrl-C loops.
Frequency is a raw 16-bit word, not Hz. For a longer scope capture, use
`utils\vera psg tone 1181 32`, then explicitly stop it. Volumes outside 0-63 are
now rejected rather than wrapping. Legacy tone keeps its original `$20` pulse
width; the controlled test uses `$3F`. Oscillator programming mutes first and
enables the requested volume only after frequency/waveform setup.

## Probe Before Rebuilding The Amplifier

First measure supply pins relative to circuit GND and scope the VeraX analog
audio output during `psg test`. Use a high-impedance probe and inspect both DC
level and AC waveform. Scope ground belongs on circuit GND, not the negative
rail or a virtual reference. A roughly 440 Hz component should appear and then
stop. Do not connect an unidentified digital audio pin directly to speakers.

If a signal exists there, follow the copied Sirius chain:

| Stage | Right channel | Left channel | Expected relationship |
| --- | --- | --- | --- |
| VERA input | U22 pin 10 | U22 pin 5 | Source signal |
| Unity buffer | U22 pin 8 | U22 pin 7 | Tracks the input |
| Inverting mixer | U22 pin 14 | U22 pin 1 | About -1.5 AC gain for the VERA path |
| Coupled line output | After C46/R23 | After C47/R24 | AC signal to powered-speaker input |

The Sirius VERA inputs use 10k resistors and 15k feedback resistors; the 1nF
feedback capacitors roll off high frequencies. Output coupling is 2.2uF followed
by 100 ohms. The sheet itself has a TODO about checking line level. If a full
OtterX mute relay was also copied, probe before and after that relay as separate
stages; this software does not drive an OtterX mute relay.

These are **line-output** circuits for powered speakers/amplifier inputs, not
drivers for a passive 8-ohm speaker.

## Circuit Options

To supply the Sirius TL074 circuit, use a supply with +12 V, 0 V/common and
-12 V outputs. Pin 4 connects to +12 V and pin 11 to -12 V; the schematic's
GND points and VERA ground connect to 0 V/common. The TL074 has no dedicated
ground pin. Put 100nF ceramic bypass capacitors from each supply rail to circuit
GND near the chip. With the meter's black lead on circuit GND, confirm about
+12 V at pin 4 and -12 V at pin 11 before attaching audio signals.

A dual-rail bench supply or a suitable regulated 5 V-to-+/-12 V DC/DC module
can provide these rails. Two separate bench channels can be series-connected
only if the supply manual permits it and their outputs are isolated/floating;
the supply model must be checked first. An ordinary +12 V/GND adapter does not
provide -12 V. Do not use a resistor divider as a substitute power rail.
The amplifier rails are separate from the VERA/CPU +5 V power connection.

With proper +/-12 V available, keeping the TL074 and correcting the copied
Sirius supply is the smallest change. For VERA-only audio, a simpler alternative
is one unity-gain follower per channel: AC-couple the input, bias its non-inverting
input to GND through 47k, connect output to inverting input, and AC-couple the
output through 2.2uF and 100 ohms to the powered-speaker input. Decouple both
supply rails. This removes the unused YM/card mixer branches. Confirm input and
output amplitudes before adding gain.

For the reported **+5 V-only** setup, a proposed LM324AN debug buffer is more
appropriate. This is a simple unbuilt starting circuit, not a validated board
design or a drop-in substitution into the grounded Sirius mixer:

1. Pin 4 to +5 V; pin 11 to GND. Add 100nF and 10uF supply decoupling nearby.
2. Make `VREF` near 2.0 V: 15k from +5 V to VREF, 10k from VREF to GND, with
   10uF and 100nF from VREF to GND. VREF is an internal bias, not speaker ground.
3. For the first channel, feed the analog signal through a nonpolar 1uF capacitor
   to pin 3. Connect 47k from pin 3 to VREF. Connect pin 2 directly to output pin 1.
4. Pin 1 goes through a nonpolar 2.2uF capacitor and 100 ohms to the powered
   speaker's input; put 47k from the jack-side signal to GND for a defined DC level.
5. Duplicate with input pin 5, feedback pin 6 and output pin 7 for stereo.
   Configure unused channels as followers at VREF: pin 10 to VREF, pin 9 to pin 8;
   pin 12 to VREF, pin 13 to pin 14. Do not leave their inputs floating.

### Explicit LM324AN Pin-to-Pin Map

This map is for the **LM324AN, 14-pin PDIP**, using amplifier A for left and B
for right. It is not a pinout for a part marked LM342. View the chip from above,
with the notch at the top: pin 1 is upper left; pins 1-7 run down the left side
and pins 8-14 run up the right side. Pin functions follow the
[manufacturer's 14-pin top-view diagram, page 3](https://www.ti.com/lit/ds/symlink/lm324.pdf).

```text
                 notch
              +---U---+
 Left OUT   1 |       | 14  unused D OUT
 Left IN-   2 |       | 13  unused D IN-
 Left IN+   3 |       | 12  unused D IN+
 +5 V       4 |       | 11  GND
 Right IN+  5 |       | 10  unused C IN+
 Right IN-  6 |       |  9  unused C IN-
 Right OUT  7 |       |  8  unused C OUT
              +-------+
```

Use one common **GND** node for supply return, VERA ground and speaker-jack
sleeve. **VREF is a separate approximately 2 V node; never wire it directly to
GND or to the speaker sleeve.** Make the following connections with power off.

| U1 pin | Function | Connect to |
| ---: | --- | --- |
| 1 | Left buffer output | Direct wire to pin 2; also one side of C3 |
| 2 | Left inverting input | Direct wire to pin 1 only |
| 3 | Left non-inverting input | LEFT_IN node: C1 and R3 join here |
| 4 | Positive supply | +5 V; C5 and C6 also connect from this rail to GND |
| 5 | Right non-inverting input | RIGHT_IN node: C2 and R4 join here |
| 6 | Right inverting input | Direct wire to pin 7 only |
| 7 | Right buffer output | Direct wire to pin 6; also one side of C4 |
| 8 | Unused C output | Direct wire to pin 9 only; leave this pair otherwise isolated |
| 9 | Unused C inverting input | Direct wire to pin 8 only |
| 10 | Unused C non-inverting input | VREF |
| 11 | Negative supply/return | GND for this +5 V single-supply circuit |
| 12 | Unused D non-inverting input | VREF |
| 13 | Unused D inverting input | Direct wire to pin 14 only |
| 14 | Unused D output | Direct wire to pin 13 only; leave this pair otherwise isolated |

The direct feedback jumpers are **1-to-2, 6-to-7, 8-to-9 and 13-to-14**.
Do not connect unused outputs 8 or 14 directly to VREF or GND.

Component designators below belong to this proposed buffer, not to the Sirius
schematic. Each row names both ends of a component:

| Part | Value/type | First end | Second end |
| --- | --- | --- | --- |
| R1 | 15k | +5 V | VREF |
| R2 | 10k | VREF | GND |
| C7 | 10uF electrolytic | Positive to VREF | Negative to GND |
| C8 | 100nF ceramic | VREF | GND |
| C5 | 100nF ceramic | Pin 4 / +5 V | Pin 11 / GND; place close to U1 |
| C6 | 10uF electrolytic | Positive to +5 V | Negative to GND |
| C1 | 1uF nonpolar | VERA analog LEFT output | LEFT_IN / pin 3 |
| R3 | 47k | LEFT_IN / pin 3 | VREF |
| C2 | 1uF nonpolar | VERA analog RIGHT output | RIGHT_IN / pin 5 |
| R4 | 47k | RIGHT_IN / pin 5 | VREF |
| C3 | 2.2uF nonpolar | Pin 1 | LEFT_AC node |
| R5 | 100 ohms | LEFT_AC node | Left jack signal / tip |
| R7 | 47k | Left jack signal / tip | GND |
| C4 | 2.2uF nonpolar | Pin 7 | RIGHT_AC node |
| R6 | 100 ohms | RIGHT_AC node | Right jack signal / ring |
| R8 | 47k | Right jack signal / ring | GND |
| Ground wire | Direct wire | VERA ground | Supply GND / pin 11 |
| Ground wire | Direct wire | Speaker-jack sleeve | Supply GND / pin 11 |

Tip/left, ring/right and sleeve/ground refer to a standard stereo TRS connector;
identify the actual jack's solder terminals from its pinout or continuity test.
VERA analog LEFT/RIGHT refer to the board's actual analog output signals: VeraX
connector pin numbers have not been confirmed, so none are invented here.

Before connecting VERA or powered speakers, power only the buffer. With the
meter's black lead on GND, expect pin 4 near +5 V, pin 11 at 0 V, VREF near 2 V,
and pins 1, 3, 5, 7, 8, 10, 12 and 14 near 2 V. Jack tip and ring should settle
near 0 V DC. These are quiescent checks, not proof of audio operation. This
proposed circuit remains untested on the user's hardware.

```text
VERA analog -- 1uF --+--> (+) LM324 unity follower
                    |
                   47k        output --------> (-)
                    |
                 VREF ~2V

output -- 2.2uF -- 100R --+--> powered-speaker line input
                        |
                       47k
                        |
                       GND
```

Before connecting VERA, the buffer output should sit near 2 V and the jack-side
signal near 0 V DC. Start with small AC signals (about 0.5 V peak or less at the
biased op-amp input), low powered-speaker gain, and verify unclipped waveforms.
If attenuation is needed, use a 10k input potentiometer ahead of the input
coupling capacitor, with its low end at GND and wiper feeding the capacitor.
The LM324 is not rail-to-rail: input common-mode and output swing limits leave
less headroom at +5 V. This is a convenient diagnostic buffer; a clean TL074
dual-supply design is the better audio-oriented option of the two provided parts.

## Validation And Sources

`make test_psg` exercises the actual app-linked command on both cc65/sim65 and
z88dk/SDCC/ticks, with fake VERA, UART/adapter events and video sync. Seventeen
cases per CPU cover pulse/noise, stereo routing, raw commands, volume limits,
stop-all, pre-start/in-test Ctrl-C, mirror faults, missing sync and version reads.
They assert writes stay in PSG space and do not change IRQ enables or other
status bits. They cannot validate an actual DAC, scope trace or amplifier.

- [Original VERA reference](https://github.com/fvdhoef/vera-module/blob/rev4/doc/VERA%20Programmer%27s%20Reference.md)
- [X16 VERA reference](https://github.com/X16Community/x16-docs/blob/master/X16%20Reference%20-%2009%20-%20VERA%20Programmer%27s%20Reference.md)
- [VERA RTL, VSYNC status](https://github.com/X16Community/vera-module/blob/main/fpga/source/top.v)
- [Sirius schematic, audio page 3](https://github.com/RetroRemake/OtterX_Assembly/blob/main/OtterX%20Schematics%20-%20Sirius%20PCB.pdf)
- [ST TL074 datasheet](https://www.st.com/resource/en/datasheet/tl074.pdf)
- [ST LM324/LM324A datasheet](https://www.st.com/resource/en/datasheet/lm324.pdf)
- [TI LM324 datasheet, input/output limits](https://www.ti.com/lit/ds/symlink/lm324.pdf)

The supplied local Sirius PDF was inspected directly, not inferred from its
filename. The Tindie VeraX page could not be fetched, so its connector pinout is
not treated as verified here. Keep physical sound acceptance open until measured.
