# Manufacturing review

**Standalone prototype files generated. Production remains on hold for engineering review.** [Standalone prototype packages and order checks](output/fabrication/Prototype-order.md). The ZIPs cover only the standalone KiCad revisions. The owner ordered prototypes from JLCPCB. The timing options remain in their factory state for initial testing.

## Verification of the routed boards

| KiCad project | Function | Layers | ERC errors | ERC warnings | DRC findings | Unconnected | Schematic differences |
|---|---|---:|---:|---:|---:|---:|---:|
| [6502](sbc/6502/6502.kicad_pro) | Single-board computer | 4 | 0 | 295 | 0 | 0 | 0 |
| [Z80](sbc/Z80/Z80.kicad_pro) | Single-board computer | 4 | 0 | 279 | 0 | 0 | 0 |
| [cpu-6502](modular/rev-a/cpu-6502/cpu-6502.kicad_pro) | Modular | 4 | 0 | 0 | 0 | 0 | 0 |
| [cpu-z80](modular/rev-a/cpu-z80/cpu-z80.kicad_pro) | Modular | 4 | 0 | 0 | 0 | 0 | 0 |
| [memory](modular/rev-a/memory/memory.kicad_pro) | Modular | 4 | 0 | 0 | 0 | 0 | 0 |
| [backplane](modular/rev-a/backplane/backplane.kicad_pro) | Modular | 4 | 0 | 0 | 0 | 0 | 0 |
| [console](modular/rev-a/console/console.kicad_pro) | Modular | 4 | 0 | 0 | 0 | 0 | 0 |
| [video](modular/rev-a/video/video.kicad_pro) | Modular | 4 | 0 | 0 | 0 | 0 | 0 |
| [cpu-6809](modular/drafts/cpu-6809/cpu-6809.kicad_pro) | First-pass layout | 4 | 0 | 0 | 0 | 0 | 0 |

The checks used KiCad CLI with zone refill and schematic parity enabled. ERC warnings on the revised SBCs are imported off-grid endpoints. The modular symbols use passive pin types, so verify pin directions, bus ownership and logic levels independently. The other [CPU studies](modular/drafts/README.md) have unrouted connections and are excluded above.

## Standalone 6502 and Z80

Fit R110 on both boards and R111 on the Z80. Keep the rear timing links in the [factory state](sbc/Bus-options.md). JP101 carries VERA IRQ on each assembly. The Z80 WAIT pull-up and the direct 6502 bypasses preserve the original 10 MHz behavior. The current timing budgets still apply with the factory links.

**Both working originals run at 10 MHz. Keep that target for both revisions.** The memory and I/O timing budgets require validation during prototype bring-up before any production order. See the [comparison and proposed changes](sbc/Power-and-timing.md).

1. Check component markings, orientation and fit. The owner accepts RP1. Verify CN1 tip, ring and sleeve with the actual jack and plug. Check CPU orientation, sockets, oscillator pin 1, the I/O pin numbering, THT audio components and the VERA connector. Fit just one reset option per [the assembly table](README.md#assembly).
2. The owner accepts the VERA X hole pattern and confirms connector and standoff height. Both drill exports agree with the reference pattern. The [fit drawing](output/pdf/VERA-X-fit.pdf) is optional.
3. Use the FTDI build with J24 on 2-3. Verify the adapter rating, loaded current and minimum rail at the CPU and VERA. For an optional barrel build, qualify the regulator, heatsink, jack and supply separately.
4. Review PLD pin maps and actual programmed images. Check GAL delay, device thresholds, memory access time and far-end strobe and clock paths at the selected oscillator rate. These layouts still have inner +5 V layer signal traces. See the [standalone layout notes](README.md#layout-and-release-review).
5. Compare the routed Z80 translation to the tested physical board. The new revision adds the RTC, stereo line output and clock/reset options. See the [bring-up checks](sbc/Bring-up.md). A working original board does not validate the new copper.

## Modular cards

The [six Rev A prototype packages](output/fabrication/modular-rev-a/Prototype-order.md) include Gerbers and drills for bare-board quotes at 1.6 mm. The backplane connector fit, loaded power and bus timing still need verification before a production run.

1. Review the [system interface](modular/rev-a/README.md), DIN connector mating drawings, slot current budget, fuse, external switch ratings and installed-card spacing. Use J7 with a current-limited regulated 5 V supply and JP30 on 2-3 for initial checks. Qualify the optional 7805 path separately. Check that all older cards accept the added grounds.
2. Review the [fitted logic](modular/rev-a/logic/README.md) and check the programmable devices against the installed CPU. Verify both power-up maps, reset release, transceiver turnaround, SRAM write timing, low and high byte strobes and ROM-off behavior before ordering a complete system.
3. Verify the selected DIN headers and socket bodies by mating samples and an enclosure drawing. Review clock loading, return paths around antipads, local bypassing and voltage at the last slot under peak load. Four layers and clean connectivity alone cannot establish those margins.

## Release sequence

After approving the part, electrical and mechanical checks, regenerate the plots and drill files from the exact frozen revision. Compare the outer and inner copper, solder mask, board edge, plating and NPTH list against the board house rules. Build a small first article before releasing a production quantity. Verify bench supply, reset, clock, ROM fetch, bank mapping, full RAM test and I/O before building a batch. No hardware measurement or manufacturing sign-off is implied by this review.
