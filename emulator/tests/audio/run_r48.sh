#!/usr/bin/env bash
set -eu
source_root=${1:?usage: run_r48.sh R48_FPGA_SOURCE [OUTPUT_DIR]}
out=${2:-output/experiments/emulator-r48-audio}
mkdir -p "$out"
printf '%s  %s\n' \
  39c86fa6bf6531455a42880cc1d36a316518908003af6c7e9ff39704d3ef77df "$source_root/audio/audio.v" \
  f5c07182bb5c3f1af2c952c8a709f203d911bf8bc82897ed1dac66a0427b7110 "$source_root/audio/psg.v" \
  46046683491b8b264e63ad069c85c30157f3de1ec773a9af3a51393c2af43b29 "$source_root/audio/pcm.v" \
  3e47723716e837b0cbf9e6a710713c58dc452b234bee16247b07cf53b3214255 "$source_root/audio/audio_fifo.v" \
  766d2d3a16c10cf5f8b101e7e8ddb60d092d8439450639c11a53c82d217f81ed "$source_root/audio/dacif.v" \
  6b3ad6ce1c1131e63e36dccbb21f02f67d117679bf90fb7bd0a8222120c0ecc4 "$source_root/dpram.v" | sha256sum --check
iverilog -g2012 -DR48_TRACE -s test_pcm -o "$out/pcm.vvp" emulator/tests/audio/test_pcm.v \
  "$source_root/audio/pcm.v" "$source_root/audio/audio_fifo.v"
vvp "$out/pcm.vvp" "+volumes=$out/volumes.csv"
iverilog -g2012 -DR48_TRACE -s test_pipeline -o "$out/pipeline.vvp" emulator/tests/audio/test_pipeline.v \
  "$source_root/audio/audio.v" "$source_root/audio/psg.v" "$source_root/audio/pcm.v" \
  "$source_root/audio/audio_fifo.v" "$source_root/audio/dacif.v" "$source_root/dpram.v"
vvp "$out/pipeline.vvp" "+trace=$out/pipeline.csv"
