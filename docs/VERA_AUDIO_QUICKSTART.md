# VERA audio: LM324AN, +5 V, powered speakers

Confirmed parts/setup, 2026-11-29. Start with **one channel**. This proposed
breadboard buffer still needs physical validation; software/register tests pass.
It provides a line signal to powered speakers. The older TL074/Sirius circuit
and its dual supply are described separately in [the investigation](VERA_AUDIO_BRINGUP.md).

## Parts for the first channel

- LM324AN DIP-14; regulated +5 V and common GND.
- Resistors: one 15k, one 10k, two 47k, one 100 ohm.
- Capacitors: two 100nF ceramic, two 10uF electrolytic, one **nonpolar** 1uF,
  one **nonpolar** 2.2uF. Film or bipolar audio coupling capacitors avoid
  assuming the unknown DC voltage at the VERA output.
- Powered-speaker input/jack and the board's identified **analog** audio L and GND.
  Connector pin positions vary: use the labels for your VeraX board.

## 1. Wire power and bias

Make connections with power off. View the chip from above, notch at the top:

```text
                 notch
              +---U---+
      OUT A 1 |       | 14 OUT D
       IN-  2 |       | 13 IN-
       IN+  3 |       | 12 IN+
       +5V  4 |       | 11 GND
       IN+  5 |       | 10 IN+
       IN-  6 |       |  9 IN-
      OUT B 7 |       |  8 OUT C
              +-------+
```

Pin assignments and +5 V supply suitability follow the legacy LM324A sections
of the [TI datasheet](https://www.ti.com/lit/ds/symlink/lm324.pdf), including
the 14-pin top view on page 3. This part is not rail-to-rail; the bias below
allows a modest AC signal around 2 V.

1. Connect pin **4 to +5 V**, pin **11 to GND**.
2. Put **100nF and 10uF** between +5 V and GND, close to the chip.
   The electrolytic's positive lead goes to +5 V.
3. Make a separate bias node, **VREF**:

   ```text
   +5 V --- 15k ---+--- 10k --- GND
                  |
                 VREF (about 2 V)
                  |
               10uF || 100nF
                  |
                 GND
   ```

   Both capacitors connect from VREF to GND; 10uF positive goes to VREF.
4. Fit feedback jumpers **1-2, 6-7, 8-9, 13-14**.
5. Connect unused positive inputs **5, 10, 12 directly to VREF**.
6. Connect **47k from pin 3 to VREF** for the active channel.

**GND and VREF are different nodes.** Supply return, VERA ground and speaker
jack sleeve all share GND. VREF connects only to the bias wiring above.
Unused outputs 7, 8 and 14 connect only to their feedback partners.

With audio and speakers disconnected, power up and measure relative to GND:

| Point | Expected DC |
| --- | --- |
| Pin 4 | About +5 V |
| Pin 11 | 0 V |
| VREF | About +2 V |
| Every other IC pin | Near VREF, about +2 V |

If a signal pin sits near a supply rail, correct the wiring before continuing.
Power off to add the signal connections.

## 2. Add the first audio channel

```text
VERA analog L -- 1uF nonpolar -- pin 3
                                 |
                                47k  (already fitted)
                                 |
                                VREF

pin 1 -- 2.2uF nonpolar -- 100 ohm -- speaker LEFT / jack tip
                                        |
                                       47k
                                        |
                                       GND

VERA GND ------------------------------ GND
speaker jack sleeve ------------------- GND
```

Leave the jack's right/ring contact unconnected for this first test. The
jack-side signal should settle near **0 V DC**; pin 1 remains near **2 V DC**.
Use a high-impedance scope probe with its ground clip on **GND**. Begin with
a small signal, around 0.5 V peak or less at pin 3 relative to VREF. If it
clips, reduce the source level or use the attenuation option in the detailed notes.

## 3. Play and stop a known tone

Start with powered-speaker volume low. From the SD root on either CPU:

```text
utils\vera psg status
utils\vera psg test pulse left
utils\vera psg stop
```

Expect a roughly **440 Hz tone for two seconds**, then silence. The middle
command handles its own stop; the explicit STOP is also useful during diagnosis.
For a longer scope capture:

```text
utils\vera psg tone 1181 32
utils\vera psg stop
```

The continuous TONE command returns to the shell and keeps playing until STOP.
`1181` is the frequency word, not a frequency in Hz. Compare the waveform at
VERA L, pin 3, pin 1, then the jack tip. Input and output coupling remove their
respective DC offsets. If the software mirror matches but no source waveform
exists, investigate VERA before changing the buffer.

## 4. Add stereo after the first channel works

Power off. **Remove the direct pin-5-to-VREF wire.** Replace it with 47k from
pin 5 to VREF. Keep the 6-7 feedback jumper. Add:

- VERA analog R through another nonpolar 1uF to pin 5.
- Pin 7 through nonpolar 2.2uF, then 100 ohms, to jack ring/right input.
- 47k from jack ring to GND.

Run `utils\vera psg test pulse right`, then `utils\vera psg test` for both sides,
and `utils\vera psg test noise both`. Confirm left/right routing and silence
after each test. Repeat on both CPU systems. During a timed test press Ctrl-C
and confirm silence; then rerun to confirm recovery.

## 5. Check BASIC's sound cleanup on each CPU

Run `basic` and enter:

```basic
10 SOUND 0,1181,24:FRAME 30
20 FRAME 120
30 END
RUN
```

Expect a tone, then silence when the program ends. Replace line 20 with
`20 PRINT 1/0` and RUN again: expect an error and silence. Next replace line
20 with `20 GOTO 20`, RUN, and press **Ctrl-C while the tone plays**: expect
a Break message and silence. Restore `20 FRAME 120` and RUN once more to
confirm recovery. Type `BYE` at Ready to return to the shell.

For explicit MUTE, insert `25 MUTE` before a normal RUN. These checks use
the existing [SOUND/MUTE contract](BASIC_REFERENCE.md#sound).

Record supply/VREF/output DC measurements, which channels were audible, and
whether normal completion, error and Ctrl-C all muted. Keep the audio and final
BASIC hardware [release gates](BASIC_RELEASE_CHECKLIST.md) open until those
results have been recorded.
