# Three-zone campaign and controls

2026-12-10. After the [performance/memory selection](RAYCAST_FINISH.md)
passed on both physical boards, this combined update adds three original zones,
zone/progression messages, revised help text and SNES X door use. The user
reports both updated systems running. Both boards pass the physical serial
lifecycle check below; a complete campaign playthrough on hardware remains
outside that check.

Each zone requires the blue keycard, opening the security door, clearing five
sentinels and reaching the southeast airlock. R retries during play. After
defeat, victory or the last zone, press SNES X or R to retry, advance or start
again respectively. Settings survive a retry or advance. Health, enemies, key,
door and pickups reset. Each application launch starts a new campaign. There is no save/progression file.

The later zones each change 24 interior cells in the base arena, making different
routes and cover while retaining spawn, pickup, door and exit positions. These
are compact variations within the existing 16x16 arena budget. Enemy behavior,
weapons, difficulty rules and sound effects remain as before. All content is
original; no external code or artwork was incorporated.

SNES port 1 X opens doors in play. The result prompt requires a new press,
so holding X cannot skip the result. Use the D-pad and A/B to select Start
Game, Help or Quit. Y opens or closes Help, including in a paused game.
Use matching revision 10 RAYCAST.COM, RAYENG.OVL and RAYMENU.OVL together.
The original hardware evidence below predates this menu and controller update.

Both revision 10 emulator runs start from the title with A, use X to retry a
loss, advance through three zones and wrap back to zone 1. A held X through
the airlock leaves the result visible until release and another press. The
fixture arranges combat and camera state in RAM, so physical difficulty and
readability still need playtesting. The Z80 build uses a direct assignment for
the result action. With a compound OR, the optimizer emitted the OR without
writing the result back and pad retry stalled despite a recorded button edge.

## Evidence and limits

Frozen candidates are in `output/tests/raycast-campaign/accepted/{6502,z80}`.
The baseline is a byte-identical copy of the physically validated performance
selection, with its existing benchmark/scene logs reused. Run
`scripts/performance/report_raycast_campaign.ps1` to verify promoted identities, source
captures, first-zone viewport pixels, benchmark/scene completeness and memory.
Historical performance reports are preserved separately.

| CPU | Fixed 40 ms/picture | Fixed 40R ms/picture | Frontend RAM end | Engine RAM end |
| --- | ---: | ---: | --- | --- |
| 6502 | 76.004 | 66.714 | $7CF8 | $25DF |
| Z80 | 144.697 | 128.417 | $7D6A | $22B6 |

The content update retains the performance selection's rendering cost: the Z80
fixed totals match exactly; 6502 differs by under 0.01%. These are fixed-work
emulator results at 10 MHz, not a new physical measurement or a worst-case frame
rate promise. The 10 Hz simulation and detail modes are unchanged.

The 6502 frontend has 8 bytes before its existing $7D00 memory gate and retains
the full 512-byte software-stack reservation. Its engine has 33 bytes before
$2600. Z80 frontend RAM has 150 bytes before $7E00; its engine has 842 bytes.
Further features must respect these margins or first reclaim space.

Both compiler model fixtures verify distinct maps, closed borders, the locked
route, reachable key, and every floor/spawn/item/exit after opening the door.
Actual guest tests exercise all three zones, retry, victory/final wrap,
help/engine replacement restoration and controller door use. Existing combat,
audio, cleanup, cached relaunch and sustained-input checks also apply. The
module fault suite includes missing/corrupt overlays and a valid-envelope CRC
with an old private revision, to exercise the game's ABI guard.

The final staged `scripts/test/test_raycast.ps1 -GuestOnly -Faults` run passes on
both CPUs with `JRE8BOS_RAYCAST_STREAM_HZ=30` and
`JRE8BOS_RAYCAST_MIXED_STREAM=1`: all six 80/40/40R stream cases release cleanly,
drain their queues and report zero drops. Each device sends 30 reports/second.
All eight overlay fault cases restore the console/palette. Observed stack use
is 189 bytes of the 6502's reserved 512; the Z80 run leaves 389 bytes above its
stack floor. These observations cover the exercised paths, not every possible
future stack path.

Raw logs use `output/logs/raycast-campaign-*`. New zone screenshots are
`output/tests/raycast-campaign/accepted/<cpu>/play-<cpu>-zone2.bmp` and `zone3.bmp`.
Machine-readable evidence: [timing](RAYCAST_CAMPAIGN_TIMING.csv),
[scenes](RAYCAST_CAMPAIGN_SCENES.csv), [memory](RAYCAST_CAMPAIGN_MEMORY.csv),
[artifacts](RAYCAST_CAMPAIGN_ARTIFACTS.csv) and
[source identities](RAYCAST_CAMPAIGN_SOURCES.csv).

## Physical lifecycle validation

On 2026-12-10, `scripts/test/test_raycast_serial.ps1 -CheckStaged -LogPrefix
raycast-campaign` passed on COM3 (6502) and COM4 (Z80), 38400 baud. Installed
sizes of all four game files and both checked overlay headers match the staged
selection. Each board completed two launches, help/return, discrete movement,
fire, pause, detail/turn changes, door-use and retry command delivery, followed
by Q and Ctrl-C returns. Both were left at the root shell prompt. Serial checks
observe launch/continued execution/exit; they do not read back the graphical
scene or prove the effect of every command. Full three-zone progression and
held-controller checks remain emulator evidence.

Frozen transcripts and results are in `output/tests/raycast-campaign/` as
`raycast-campaign-physical-{6502,z80}.txt` and
`raycast-campaign-physical-lifecycle.json`. The content binaries have not changed
since installation. This was a lifecycle check; no new physical FPS result is
claimed.

## Revision 10 board check

On 2026-12-28 the owner confirmed X at the airlock and liked the menu and
Help. COM3 (6502) and COM4 (Z80) passed the staged serial lifecycle check at
38400 baud with log prefix `raycast-menu`. CRC32 matched the staged COM and
both overlays on each board. Each completed two launch/help/control/exit
cycles plus a third run with S, Space, H, W and Space to exit via Quit.
Both returned to the root shell. This checks menu behavior through the
observed exit. The guest covers all three zones with controlled combat setup.

The owner also completed a controller-only playthrough and reported it went
well. This closes campaign acceptance on 2026-12-28. The playthrough report
did not specify which CPU was used.

## Install

Copy each CPU's staged `output/sd/<cpu>/GAMES` folder to its SD card. Install
RAYCAST.COM, RAYENG.OVL and RAYMENU.OVL together; RAYBENCH.COM is also staged.
Revision 10 adds the selection callback to the menu interface. Install the
matching trio even if a previous version already runs. RAYCAST alone requires
no firmware change. For shell completion, copy SYSTEM.BIN, OS/TAB.COM and
OS/HELP.COM from the same CPU's staged root and OS directory too.
