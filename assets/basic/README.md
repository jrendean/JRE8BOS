# BASIC programs on the SD card

Start at the `A:\>` shell prompt. Type `BASIC BASIC/LEARN/COUNT.BAS` to
count from one to five. To see how it works, enter these commands one at
a time:

```text
BASIC
LOAD "BASIC/LEARN/COUNT.BAS"
LIST
RUN
BYE
```

`BASIC` is the command. The second `BASIC` is the directory. Use
`DIR BASIC/LEARN`, `DIR BASIC/DEMOS` or `DIR BASIC/TESTS` to browse the card.
Launch from the root so programs can find their data and graphics.

## LEARN - 11 short examples

| Program | What to look for |
| --- | --- |
| [COUNT](LEARN/COUNT.BAS) | A counter and a conditional jump |
| [TABLE](LEARN/TABLE.BAS) | Print a table of numbers, squares and cubes |
| [INPUT](LEARN/INPUT.BAS), [INPUTSTR](LEARN/INPUTSTR.BAS) | Enter two numbers or a name and city |
| [DATA](LEARN/DATA.BAS), [ARRAYS](LEARN/ARRAYS.BAS) | Read stored values and add array elements |
| [STRINGS](LEARN/STRINGS.BAS), [STRFUNC](LEARN/STRFUNC.BAS) | Build and slice strings |
| [FLOW](LEARN/FLOW.BAS) | Nested loops and subroutines |
| [GWDEMO](LEARN/GWDEMO.BAS) | Named variables, a score loop and LCD output |
| [PERSIST](LEARN/PERSIST.BAS) | Load, save a copy and reload it |

## DEMOS - 10 board demonstrations

| Program | What it exercises |
| --- | --- |
| [CAPS](DEMOS/CAPS.BAS) | Board capabilities declared by the OS |
| [LEDS](DEMOS/LEDS.BAS), [LCD](DEMOS/LCD.BAS), [CLOCK](DEMOS/CLOCK.BAS) | LEDs, character display and a configured real-time clock |
| [CONTROLS](DEMOS/CONTROLS.BAS) | Mouse and controller. Space reports, R resets, Q quits. |
| [MEDIA](DEMOS/MEDIA.BAS) | Shapes and a tone. Press a key to return. |
| [TEXT](DEMOS/TEXT.BAS), [PRINTGFX](DEMOS/PRINTGFX.BAS) | Bitmap text and graphical PRINT. Q quits. |
| [SPRITE](DEMOS/SPRITE.BAS), [SPRITES](DEMOS/SPRITES.BAS) | One or four sprites using `GAMES/GAME.SPR`. Q quits. |

## TESTS - 17 checks and six support files

Start with `BASIC BASIC/TESTS/MATHCHK.BAS` and `BASIC BASIC/TESTS/READCHK.BAS`.
Both print their results without keyboard input. MATHCHK needs the
format-29 runtime. Look for three PASS lines and `MATH CHECK COMPLETE`.

| Checks | Purpose |
| --- | --- |
| [MATHCHK](TESTS/MATHCHK.BAS), [ATOMCHK](TESTS/ATOMCHK.BAS), [BRANCH](TESTS/BRANCH.BAS), [CMDCHK](TESTS/CMDCHK.BAS) | Arithmetic, fractional RND, expressions, branches and commands |
| [STRALL](TESTS/STRALL.BAS), [STRDATA](TESTS/STRDATA.BAS), [STREXT](TESTS/STREXT.BAS) | String functions, data and assignment |
| [BATCHCHK](TESTS/BATCHCHK.BAS) | String comparisons and input. Enter lowercase `hello` when prompted. |
| [FILECHK](TESTS/FILECHK.BAS), [READCHK](TESTS/READCHK.BAS) | Directory listing, line references and file channels |
| [CACHECHK](TESTS/CACHECHK.BAS), [GFXCHK](TESTS/GFXCHK.BAS) | Overlay transfers, graphics and sprites |
| [AUDIOEND](TESTS/AUDIOEND.BAS), [AUDIOERR](TESTS/AUDIOERR.BAS), [AUDIOBRK](TESTS/AUDIOBRK.BAS) | Sound stops on END, a deliberate division error or Ctrl-C |
| [SFXCHK](TESTS/SFXCHK.BAS), [SFXBRK](TESTS/SFXBRK.BAS) | Effect playback, mute and Ctrl-C |

Keep `READONE.TXT`, `READTWO.TXT` and `ICON0.SPR` through `ICON3.SPR` in
`BASIC/TESTS`. They supply file records and graphics for the checks.

## Updating a card

Copy `LEARN`, `DEMOS` and `TESTS` from
`output/sd/<cpu>/BASIC/` into the card's `BASIC` folder. Both CPU versions
use the same sample files. Include the six support files with the checks.
Leave the BASIC runtime in `OS` and the shared sprite in `GAMES`.

A folder merge leaves the old loose files in place. Check the new paths before
removing the old distributed copies. Keep your own programs and saved copies.
See the [language reference](../../docs/basic/BASIC_REFERENCE.md) for LOAD and SAVE.
