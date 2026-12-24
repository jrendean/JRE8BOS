#!/usr/bin/env bash
set -eu
source_root=${1:?usage: run_r48.sh R48_FPGA_SOURCE [OUTPUT_DIR]}
out=${2:-output/experiments/emulator-r48-graphics}
mkdir -p "$out"
printf '%s  %s\n' \
  c1642f07c2343280a787a097efd646e514ff6b503dd1821704ac2bc817fabc72 "$source_root/vram_if.v" \
  13038c4c500ab6d9d12b1229241f661c86e56403da615f256e5af0d0d83401bb "$source_root/main_ram.v" \
  e3d94da689a6a5ed0ac0085208dd86c0c1023ab8e07c7f66a8187e88204e8325 "$source_root/graphics/layer_renderer.v" \
  33cbb1f13f6516b036ea59f1ee760637bbf92fc4106e15c1a4e21e59692268b2 "$source_root/graphics/sprite_renderer.v" | sha256sum --check
iverilog -g2012 -s test_graphics -o "$out/graphics.vvp" emulator/tests/graphics/test_graphics.v \
  "$source_root/vram_if.v" "$source_root/main_ram.v" "$source_root/graphics/layer_renderer.v" "$source_root/graphics/sprite_renderer.v"
vvp "$out/graphics.vvp" "+trace=$out/graphics.csv" "+buffers=$out/graphics.bin"
