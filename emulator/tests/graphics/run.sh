#!/usr/bin/env bash
set -eu
source_root=${1:?usage: run.sh VERA_FPGA_SOURCE_DIR [OUTPUT_DIR]}
out=${2:-output/experiments/emulator-graphics}
mkdir -p "$out"
printf '%s  %s\n' \
  73cef1df427d9d393d77cec48eea73f5910c4030ad549a1d4381c0fa8d18c96f "$source_root/vram_if.v" \
  ceea47eaad87aecd6c1e72d64e1130b57da353c60d72489965601d51e72290a2 "$source_root/main_ram.v" \
  e980ec293277de523d295e9c4fec84dee17c49c27a70e3a45ee2384f9d99f083 "$source_root/graphics/layer_renderer.v" \
  33cbb1f13f6516b036ea59f1ee760637bbf92fc4106e15c1a4e21e59692268b2 "$source_root/graphics/sprite_renderer.v" |
  sha256sum --check
iverilog -g2012 -s test_graphics -o "$out/graphics.vvp" \
  emulator/tests/graphics/test_graphics.v "$source_root/vram_if.v" "$source_root/main_ram.v" \
  "$source_root/graphics/layer_renderer.v" "$source_root/graphics/sprite_renderer.v"
vvp "$out/graphics.vvp" "+trace=$out/graphics.csv" "+buffers=$out/graphics.bin"
