#!/usr/bin/env bash
set -eu
# External RTL remains outside the product/source distribution.
reference=${1:?usage: run.sh /path/to/pinned/fpga/source/audio [output-directory]}
destination=${2:-output/experiments/emulator-audio}
ram=${3:-$reference/../dpram.v}
mkdir -p "$destination"
printf '%s  %s\n' \
    9afa5eaf1d6d8b9b86a3084971f97171d109821189383ca313898ac704ff954d "$reference/pcm.v" \
    3e47723716e837b0cbf9e6a710713c58dc452b234bee16247b07cf53b3214255 "$reference/audio_fifo.v" \
    dfc97e55dc06d2d5d22fd92451d24bca7e8dcfd1d7eb1aaf02160823a9db4b7c "$reference/psg.v" \
    ad8520e30b9dba0c4d8317109dc49d239330b894ab83a12478b204267afe20f3 "$reference/audio.v" \
    766d2d3a16c10cf5f8b101e7e8ddb60d092d8439450639c11a53c82d217f81ed "$reference/dacif.v" \
    6b3ad6ce1c1131e63e36dccbb21f02f67d117679bf90fb7bd0a8222120c0ecc4 "$ram" |
    sha256sum --check
iverilog -g2012 -s test_pcm -o "$destination/pcm.vvp" \
    emulator/tests/audio/test_pcm.v "$reference/pcm.v" "$reference/audio_fifo.v"
vvp "$destination/pcm.vvp"
iverilog -g2012 -s test_pipeline -o "$destination/pipeline.vvp" \
    emulator/tests/audio/test_pipeline.v "$reference/audio.v" "$reference/psg.v" \
    "$reference/pcm.v" "$reference/audio_fifo.v" "$reference/dacif.v" "$ram"
vvp "$destination/pipeline.vvp" "+trace=$destination/pipeline.csv"
