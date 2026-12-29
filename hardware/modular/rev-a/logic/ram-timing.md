# Shared SRAM at 10 MHz

Use one host with JP1 open, both low-byte HCT245s fitted and the same shared RAM/ROM board. Both Y1 oscillators stay at 10 MHz. The figures below model edges at chip pins, with positive slack meaning time left for everything omitted. They are estimates for first hardware.

## Profiles and programming

Use the [socket table](README.md). Program the memory U2 LANES and the matching CPU U2 and U4 together with power off for insertion. RANGES and the memory jumpers stay as before. Use the same memory pair when swapping CPUs. This revision changes logic only. There are no jumper, buffer or PCB changes.

| Transfer | Supplied image | Added 100 ns periods | Nominal timing |
|---|---|---:|---|
| W65C02S SRAM read | WAITC02 | 2 | 300 ns full cycle |
| W65C02S SRAM write | WAITC02 | 3 | 400 ns full cycle, 200 ns write window |
| Z80 RAM opcode fetch (M1) | Both Z80 images | 2 | 6 T states including refresh |
| Z80 ordinary RAM read/write | [Z80SAFE](Z80SAFE.jed) for first power | 2 | 5 T states |
| Z80 ordinary RAM read/write | [WAITZ80](WAITZ80.jed) for speed tests | 1 | 4 T states |

The fast Z80 image uses M1 to distinguish opcode fetch from ordinary transfers. U4 lacks a raw read/write input, so the two ordinary accesses use the same count. CP/M code running from RAM still fetches instructions with M1. Use the same CPU U2 with either U4 image. Keep FASTRAM off on the W65C02S.

## Earliest usable selects

- **W65C02S** U2 presents MEMREQ_N as a memory address indication during PHI2 low, as soon as reset is released and the high byte is outside FE. The page may change during setup. There is no side effect until a valid strobe. The bus can keep MEMREQ_N low between consecutive memory transfers. Count transfers with RD_N or WR_N.
- **Z80** Bank translation in the 4000 through 7FFF window starts from the CPU address and overlay bit before MREQ. This is equivalent to RAM selection for that window during a valid memory access. U2 forwards a qualified memory request without waiting for WR. Refresh, reset and conflicting requests are excluded.
- **Memory** U1 still checks the physical range and C21. U2 can lower SRAM CE for a populated byte lane ahead of a strobe. SRAM OE uses RD_N directly. Compare the old 6502 CE decision at the strobe plus three GAL passes against the new decision at high-byte validity plus three passes. At nominal duty that can save about 20 ns. Z80 write preselection can begin with MREQ roughly one period before WR. A normal Z80 read can already present RD with MREQ, so early CE alone need not save any time there. WE still requires a valid exclusive write and the memory transceivers require one valid transfer. The EEPROM still requires a read for selection. Check the actual address, CE and OE independently. SRAM data arrives after the last of those paths has finished.

## Read calculations

Use nominal 100 ns periods with 50 percent duty. The worksheet uses 15 ns per GAL pass, 10 ns for a single mapper pass, 31 ns each for the HCT244 and HCT157 and 33 ns per HCT245. The TI HCT data delays are maxima at 4.5 V and 50 pF over the commercial temperature range. Use 40 ns for HCT245 output enable. Assume the physical lane straps are stable. Assume 55 ns SRAM, 150 ns ROM and 25 ns Z80 data setup. These figures assume the 10 MHz Z84C00 timing column, W65C02S at 5 V and SBC logic grades. Substitute the actual parts, backplane loading and speed grades before sign-off.

| Read constraint | Calculation in ns | Available | Margin |
|---|---|---:|---:|
| 6502 mapped RAM from PHI2 falling, including 10 ns setup | 30 + 15 + 10 + 31 + 31 + 55 + 66 + 10 = 248 | 300 | 52 |
| 6502 earliest RAM CE path, including 10 ns setup | 30 + 15 + 31 + 15 + 15 + 55 + 66 + 10 = 237 | 300 | 63 |
| Z80 banked address from rising T1 to CPU data | 65 + 10 + 31 + 31 + 55 + 66 = 258 | 325 with M1 +2 | 67 |
| Z80 RAM CE from rising T1 to CPU data | 50 + 55 + 15 + 15 + 15 + 55 + 66 = 271 | 325 with M1 +2 | 54 |
| Same CE path, ordinary read | 271 | 275 with +1 | 4 |
| Same CE path, ordinary read | 271 | 375 with +2 | 104 |

The Z80 RAM CE estimate assumes the high address prefix has settled to zero, as it normally does while MREQ is inactive. On a ROM fetch the prefix also traverses a 244. Allow 105 + 15 + 31 + 30 + 150 + 66 = 397 ns against 425 ns with three waits. Verify the first access after a ROM read or overlay change. The normal read strobe path is also parallel. For instance, with RD available at 105 ns and 30 ns SRAM OE access, 105 + 15 + 30 + 66 = 216 ns. A 245 enable path can finish at 105 + 15 + 15 + 40 + 33 = 208 ns. Check the latest signal at the receiving pins.

One fewer wait gives the 6502 only 200 ns and the Z80 M1 only 225 ns after setup. The ordinary Z80 read with no waits has 175 ns. Even an ideal earlier CE cannot rescue those address paths. The trigger to chip select is only one of the timing limits. With the original Z80 bank calculation, waiting for MREQ could delay a bank address until 105 + 15 + 10 + 31 + 31 + 55 + 66 = 313 ns. Address predecode moves it to 258 ns and leaves CE as the later limit. The 4 ns left on an ordinary one-wait Z80 read can vanish with loading, route delay, clock skew, different HCT grades or a second logic pass. Use Z80SAFE until measured. At 50 percent duty the first WAIT assertion has only 100 - 55 - 25 = 20 ns available for U4 and skew. Release from the next rising edge must reach WAIT within 50 - 25 = 25 ns. Check both paths at the socket. The tap count presumes the request clears the counter in the gap and is valid by the falling T2 edge.

## Write timing and limits

A 6502 address can take 30 + 15 + 10 + 31 + 31 = 117 ns from falling PHI2 through the bank path. WE could previously start before the mux settled. U4 now opens a write 100 ns after PHI2 rises, nominally 150 ns from the preceding fall. It closes the strobe 50 ns before PHI2 falls. U2 sets CPU transceiver direction from RWB ahead of enable. One continuous write window remains during a hold.

The 6502 has up to 25 ns write data delay from rising PHI2. From window opening, allow 15 + 40 + 33 = 88 ns through U2, CPU buffer enable and memory buffer propagation. The memory buffer is enabled in parallel through two GALs and its own enable path. Add 25 ns for SRAM data overlap, already 113 ns against a 100 ns window with only two waits. Three waits allow 200 ns. The 50 ns end guard must cover both GALs and skew.

On Z80 a write can start at falling T2. One wait extends the nominal memory write by 100 ns. Check actual pin timing, including data release at the end. Extra waits alone cannot fix hold skew. At SRAM require a 45 ns minimum WE pulse, 50 ns address and CE to write completion, 25 ns data overlap and stable address when the write begins. The end is the first rising edge of CE or WE. Check that neither transceiver reverses before this edge, and that only one driver owns the backplane during read/write turnaround.

## Bench acceptance

1. Bring up one CPU, shared byte memory and console with READY_N high. Use Z80SAFE first. Check reset vectors, first RAM transfers after disabling ROM and RAM executing from the bank window.
2. Probe PHI2 or CLK at the processor, SRAM CE/OE/WE, address at the mux outputs, and D0..7 on each side of the 245s. Check 6502 read setup and hold of 10 ns each and both clock widths of 35 ns minimum. On Z80 use rising T3 for M1 and falling T3 for ordinary reads. Check WAIT setup before falling T2 and each Tw, particularly the first assertion and final release.
3. Alternate reads and writes at 3FFF/4000 and 7FFF/8000. Exercise all 32 banks, walking bits, adjacent addresses and complementary patterns. Verify refresh, repeated block copies, ROM disable, mapper writes and read-after-write at the next cycle. Confirm no RAM writes on I/O, ROM, idle, reset or refresh.
4. Repeat with the intended cards fitted. Measure the farthest slot, loaded supply and clock duty cycle. Try WAITZ80 only after the baseline works. On any lost margin, use Z80SAFE and investigate hold or contention separately. No physical card has been tested as part of this review.

## Timing references

[WDC AC limits](https://www.wdc65xx.com/wdc/documentation/w65c02s.pdf#page=25) | [Zilog 10 MHz bus limits](https://www.radiomag.com.de/datasheets/ps0178-19386.pdf#page=34) | [AS6C4008](https://www.alliancememory.com/wp-content/uploads/pdf/AS6C4008.pdf#page=4) | [HCT244](https://www.ti.com/lit/ds/symlink/cd74hct244.pdf#page=10) | [HCT157](https://www.ti.com/lit/ds/symlink/cd74hct157.pdf#page=4) | [HCT245](https://www.ti.com/lit/ds/symlink/cd74hct245.pdf#page=6) | [ATF1504AS](https://ww1.microchip.com/downloads/en/DeviceDoc/ATF1504AS%28L%29-5V-64-Macrocell-CPLD-Data-Sheet-20006580A.pdf#page=34)
