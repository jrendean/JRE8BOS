# Clocked R48 address/FX engine

`src/devices/fx.c` implements registered address/cache transitions from
`jburks/vera-module` commit `9e05b13db19a6ffa143d12c4458c8ce7c531bfeb`.
This is the public R48 behavioral candidate, not an identified source revision
for the installed 48.156.1 binary. The [physical observation](../../docs/hardware/VERA_COMPATIBILITY.md)
establishes the bank/flag/SPI contract; further FX hardware validation is separate.

The C engine retains prefetch/saved-result edges, byte/nibble steps, signed and
16-bit-hop increments, cache filling/cycling, transparency/nibble write masks,
signed multiply/accumulate, line overflow, polygon fill/poke modes and affine
map/tile lookups. Intermediate values retain their RTL widths. Arithmetic peeks
have no side effects. Power-on accumulator contents use deterministic zero;
the RTL's unconnected DSP power-on accumulator is undefined. Controller reset
retains that accumulator; the FX reset command drives its separate reset.

## Independent reference and acceptance

`tests/fx/test_fx.v` runs the original `addr_data.v`, `mult_accum.v` and
`vram_if.v`. Supplied RAM read bytes are test inputs. It checks the original
VRAM write data, nibble mask, address and access/write signals, using a detached
RAM body rather than relying on the upstream Icarus RAM write-array differences.
This is not a BRAM electrical test.

The Radiant `pmi_dsp` instance uses the iCE40 MAC16 pin/parameter contract. The
oracle uses Yosys's open `SB_MAC16` model, renaming only the module to `pmi_dsp`.
No arithmetic/state-machine logic is replaced. This is a digital primitive
reference, not a proprietary Lattice library or physical DSP validation. No
external HDL/simulator is bundled or linked into the production emulator.

With Icarus and the external hash-checked files:

```sh
bash emulator/tests/fx/run.sh /path/to/r48/fpga/source /path/to/cells_sim.v
```

Use original repository bytes (`git -c core.autocrlf=false archive` works);
Windows newline conversion changes file hashes. The generator rejects unknown
recorded values and initializes the accumulator with the actual FX command.
It covers every ordinary step/sign/port, nibble steps, cache modes/masks,
reserved addresses, signed arithmetic, line/polygon/affine modes, clipping/map
sizes and 1000 dense deterministic accesses. Expected values never come from C.

The retained `tests/fx/fx.bin` starts with `J8FX` and little-endian u32 version
1. Each record has eight u32 inputs and 45 u32 state/bus outputs. SHA-256:
`7B5AC07552909CA331859C1C7CCF732BA8BA9A970EF1F96925E713A2491A73F8`.
CTest `fx_pipeline` checks all **3653 clocks**, plus **215 active standalone
serialization continuations** and invalid-address-state rejection. MSVC/GCC
pass. Logs: `output/logs/emulator-fx-{rtl,targeted,gcc-tests}.log`.

This acceptance is the standalone engine. Runtime integration, whole-machine
snapshot migration, profile selection and physical FX workloads are separate
gates before installed-target support is complete.

## Provenance

The C transitions/masks are adapted from the MIT VERA source, copyright 2022
Frank van den Hoef; the upstream address/FX author is `mooinglemur`. Retain
[LICENSE](../third_party/vera-reference/LICENSE) and the [reference record](../third_party/vera-reference/README.md).
No other emulator implementation was imported. Test benches/comparators are
local project code; external HDL stays in the ignored research directory.

| External file | Revision | SHA-256 |
| --- | --- | --- |
| `addr_data.v` | jburks `9e05b13` | `8586ddc19d4d4f27d6252ed918e1a6963aed53388b58bad9e5ef54c8a80b850b` |
| `mult_accum.v` | same | `6eac1a49eb5a49d1bf013e31942c2f5ab4da3551fb1affad64eeaea5d2ae0bd9` |
| `vram_if.v` | same | `c1642f07c2343280a787a097efd646e514ff6b503dd1821704ac2bc817fabc72` |
| [Yosys `cells_sim.v`](https://github.com/YosysHQ/yosys/blob/62fda0c558b1a7a1124d1d64ed3b685a85bb9409/techlibs/ice40/cells_sim.v) | `62fda0c558b1a7a1124d1d64ed3b685a85bb9409` | `7ad132685c7055fa57f624a8c727eb4b8ec04ce58364bcb679d0aef62723e34b` |

YosysHQ's file is an external test dependency only; its licensing remains with
the upstream file. No Yosys source is imported or redistributed.
