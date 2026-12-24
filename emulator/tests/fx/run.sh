#!/usr/bin/env bash
set -eu
source_root=${1:?usage: run.sh R48_SOURCE_DIR YOSYS_CELLS_SIM [OUTPUT_DIR]}
dsp=${2:?missing pinned Yosys cells_sim.v}
out=${3:-output/experiments/emulator-fx}
mkdir -p "$out"
printf '%s  %s\n' \
  8586ddc19d4d4f27d6252ed918e1a6963aed53388b58bad9e5ef54c8a80b850b "$source_root/addr_data.v" \
  6eac1a49eb5a49d1bf013e31942c2f5ab4da3551fb1affad64eeaea5d2ae0bd9 "$source_root/mult_accum.v" \
  c1642f07c2343280a787a097efd646e514ff6b503dd1821704ac2bc817fabc72 "$source_root/vram_if.v" \
  7ad132685c7055fa57f624a8c727eb4b8ec04ce58364bcb679d0aef62723e34b "$dsp" | sha256sum --check
# The upstream Radiant primitive is named pmi_dsp with the iCE40 MAC16 pin/
# parameter contract. Rename only the open simulation module, not its logic.
sed 's/^module SB_MAC16 (/module pmi_dsp (/' "$dsp" > "$out/dsp_cells.v"
iverilog -g2012 -s test_fx -o "$out/fx.vvp" emulator/tests/fx/test_fx.v \
  "$source_root/addr_data.v" "$source_root/mult_accum.v" "$source_root/vram_if.v" "$out/dsp_cells.v"
vvp "$out/fx.vvp" "+trace=$out/fx.bin"
