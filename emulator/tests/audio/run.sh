#!/usr/bin/env bash
set -eu
# External RTL remains outside the product/source distribution.
reference=${1:?usage: run.sh /path/to/pinned/fpga/source/audio [output-directory]}
destination=${2:-output/experiments/emulator-audio}
mkdir -p "$destination"
printf '%s  %s\n' \
    9afa5eaf1d6d8b9b86a3084971f97171d109821189383ca313898ac704ff954d "$reference/pcm.v" \
    3e47723716e837b0cbf9e6a710713c58dc452b234bee16247b07cf53b3214255 "$reference/audio_fifo.v" |
    sha256sum --check
iverilog -g2012 -s test_pcm -o "$destination/pcm.vvp" \
    emulator/tests/audio/test_pcm.v "$reference/pcm.v" "$reference/audio_fifo.v"
vvp "$destination/pcm.vvp"
