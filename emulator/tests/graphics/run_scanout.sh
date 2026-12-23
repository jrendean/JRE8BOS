#!/usr/bin/env bash
set -eu
source_root=${1:?usage: run_scanout.sh VERA_FPGA_SOURCE_DIR [OUTPUT_DIR]}
out=${2:-output/experiments/emulator-graphics}
mkdir -p "$out"
printf '%s  %s\n' \
  b4c0fc904c05ba404be3b7306395dfa1001c2a8ef11c93cfe5f9f998f544efa0 "$source_root/composer.v" \
  d25364e72ef25fd017584b98ca7719281ca9558eed4cdaec7fda82f5522e9d3e "$source_root/video_vga.v" \
  03a967eb1415bda320cd55a6f8546e23e995509a364bd60087f4cb2ea8460b3b "$source_root/layer_line_buffer.v" \
  707d4f5c119dda3dae62cd14ca49098b89fb7cb7e013081488eb8aed6dfc12af "$source_root/sprite_line_buffer.v" \
  6b3ad6ce1c1131e63e36dccbb21f02f67d117679bf90fb7bd0a8222120c0ecc4 "$source_root/dpram.v" |
  sha256sum --check
iverilog -g2012 -s test_scanout -o "$out/scanout.vvp" emulator/tests/graphics/test_scanout.v \
  "$source_root/composer.v" "$source_root/video_vga.v" "$source_root/layer_line_buffer.v" \
  "$source_root/sprite_line_buffer.v" "$source_root/dpram.v"
vvp "$out/scanout.vvp" "+trace=$out/scanout.csv"
