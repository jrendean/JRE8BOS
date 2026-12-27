# Standalone Rev A prototype fabrication

The owner authorized a small prototype run of both standalone boards with the factory timing links and 10 MHz oscillators. These are bare-PCB packages for engineering evaluation. The [10 MHz timing review](../../sbc/Power-and-timing.md) and initial hardware tests remain open for production.

| Upload one ZIP per design | Plated round drills including vias | Plated slots | Non-plated drills | Profile cutouts |
|---|---:|---:|---:|---:|
| [6502 standalone](SBC-6502-RevA-prototype.zip) | 1207 | 5 | 8 | 5 |
| [Z80 standalone](SBC-Z80-RevA-prototype.zip) | 1292 | 5 | 8 | 5 |

## Order settings

- Each archive contains one 170 x 170 mm board with a 1.6 mm nominal finished thickness. Use four copper layers. From the component side the sequence is F.Cu (.gtl), In1.Cu (.g1, ground), In2.Cu (.g2, +5 V with signals), B.Cu (.gbl). Both inner layers are plotted as positive artwork. Use the supplied planes as drawn.
- Top and bottom solder masks are .gts and .gbs. Top and bottom legends are .gto and .gbo. The .gm1 profile defines the outside and internal cuts. Preserve both silkscreens. Vias are tented. No stencil or assembly files are required for this order.
- Each archive has nine Gerber X2 files in mm, absolute 4.6 coordinates, plus metric decimal Excellon PTH and NPTH files with the same origin. The smallest drill is 0.30 mm. Keep both drill files separate and retain the routed plated slots.
- Confirm the preview shows eight NPTH mounting holes, four 3.0 mm corner and four 3.2 mm module holes. **For CN1, check five 1.70 x 1.00 mm plated slots in PTH plus five separate approximately 1.30 mm non-plated internal cutouts in the profile.** The latter are polygons in the original jack footprint. If the fabricator misses them, request CAM review before approving. Do not duplicate the profile holes in the drill file.
- The underside copper should bridge JP101 on each and pads 1-2 of JP102, JP105 and JP106 on the 6502. Preserve the gaps on all other timing options. Use the [assembly link map](../../sbc/Bus-options.md) and [audio and RTC checks](../../sbc/Bring-up.md) when fitting the prototypes.

## File checks

KiCad 10.0.9 exported the checked standalone boards with zone refill. Each has zero DRC findings, zero unconnected items, zero schematic parity differences and zero ERC errors. Imported endpoint grid warnings are still present. The NC drill coordinates and tool sizes were compared with the board pads and vias. The four copper plots were checked against the drilled positions. Mask openings, the five internal cutouts and the default bridges were checked in the plots. Both ZIPs passed CRC and per-file byte comparisons. The [archive checksums](SHA256SUMS.txt) apply to these exact ZIPs.

| Board | KiCad PCB source SHA-256 |
|---|---|
| [6502](../../sbc/6502/6502.kicad_pcb) | `0c32e6a9c5658837dca13c34bd5a3dbd4bc4aa187a367e05379cbe6e6eeb0c5f` |
| [Z80](../../sbc/Z80/Z80.kicad_pcb) | `c109faffee0349c75997e385c074145333c0d3f2461f3f66be4bdde3636be111` |
