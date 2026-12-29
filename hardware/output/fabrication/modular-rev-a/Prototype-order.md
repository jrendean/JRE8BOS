# Rev A modular prototype fabrication

Upload each ZIP individually to [JLCPCB](https://jlcpcb.com/quote). One design per ZIP. Each is a single four-layer bare PCB. The two CPU boards are alternatives. Install one at a time.

| Board | Size (mm) | Plated round holes including vias | Plated slots | Non-plated holes | Internal profile cutouts |
|---|---:|---:|---:|---:|---:|
| [Backplane](Modular-backplane-RevA-prototype.zip) | 219 x 136 | 677 | 0 | 16 | 0 |
| [6502 CPU](Modular-cpu-6502-RevA-prototype.zip) | 159.8 x 100 | 509 | 0 | 2 | 0 |
| [Z80 CPU](Modular-cpu-z80-RevA-prototype.zip) | 159.8 x 100 | 503 | 0 | 2 | 0 |
| [Shared RAM/ROM](Modular-memory-RevA-prototype.zip) | 159.8 x 100 | 541 | 0 | 2 | 0 |
| [Console](Modular-console-RevA-prototype.zip) | 159.8 x 100 | 742 | 0 | 2 | 0 |
| [Video](Modular-video-RevA-prototype.zip) | 159.8 x 100 | 218 | 5 | 6 | 5 |

## Prototype order settings

Use nominal **1.6 mm on all six designs** for the first prototype quote. The 2.0 mm backplane quote was $89 versus $43 for 1.6 mm. Before assembly, check the finished backplane thickness against the socket minimum and support the board near the slot during insertion and removal.

- Use the same backplane ZIP for the 1.6 mm and 2.0 mm quotes. Change only PCB thickness in the quote, holding quantity, finish, copper and shipping method fixed. The two quotes use identical artwork and drills. The KiCad stack is nominally 1.6 mm. Check the selected finished thickness and tail exposure with the [actual socket](../../../modular/rev-a/README.md#din-connector-fit-and-ordering) before ordering.
- Select 1.6 mm for the five plug-in boards. Use four-layer FR-4, 1 oz outer copper, 0.5 oz inner, green mask, white legend and tented vias for the comparison. The backplane uses 0.40 mm vias. The cards use 0.30 mm vias. Select the regular 0.30 mm minimum via option for the cards. Smaller component or via drills take precedence over defaults.
- Confirm the preview shows four layers in order. F.Cu (.gtl), In1 ground (.g1), In2 +5 V (.g2), B.Cu (.gbl). Preserve positive inner artwork. Each ZIP includes both masks (.gts and .gbs), both legend plots (.gto and .gbo), one profile (.gm1), plus separate PTH and NPTH Excellon drill files. The back legends have no printed marks. No stencil, PCB assembly or panelization is required.
- Check 96 plated 1.00 mm contact holes and two 2.85 mm unplated fixing holes per DIN. The backplane has six sockets. Inspect the video card's CN1 in the CAM preview for **five 1.70 x 1.00 mm plated slots and five additional 1.30 mm unplated cutouts**. The latter are closed polygons in the profile. Ask CAM to confirm them if they are missing. Avoid drilling them twice.

## Scope of verification

KiCad 10.0.9, with zone refill on temporary copies. Each design returned zero DRC, disconnected, schematic parity and ERC findings. All 1,056 connector contacts matched the pinout. The nine Gerber functions, four copper flash locations at plated holes, rectangular outline, internal profiles and metric absolute drill positions and sizes were compared to the designs with 0.001 mm rounding allowance. The ZIPs passed CRC and byte-for-byte member checks. [SHA-256 checksums](SHA256SUMS.txt) identify the archives. These checks cover the generated bare-board files. Vendor CAM review, physical fit, populated power delivery and timing verification remain open. See the [release review](../../../RELEASE.md) and [first-power programming pairs](../../../modular/rev-a/logic/README.md).
