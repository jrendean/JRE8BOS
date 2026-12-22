#!/usr/bin/env bash
# Run from the repository root with a pinned external simavr checkout.
set -euo pipefail
if [[ $# != 2 ]]; then
    echo 'Usage: bash emulator/tests/adapter/run.sh SIMAVR_ROOT FIRMWARE_BIN' >&2
    exit 2
fi
sim=$1/simavr/sim
out=output/experiments/emulator-adapter/build
mkdir -p "$out"
printf '%s\n' 'static avr_kind_t *avr_kind[] = { NULL };' > "$out/sim_core_decl.h"
printf '%s\n' '#define CONFIG_SIMAVR_VERSION "56ceb63"' > "$out/sim_core_config.h"
sources=()
for source in "$sim"/*.c; do
    case "$source" in */run_avr.c|*/sim_elf.c|*/sim_dwarf.c) continue;; esac
    sources+=("$source")
done
# The fixture loads raw flash, so the unused upstream ELF loader can be dropped.
"${CC:-cc}" -std=gnu11 -O2 -DNO_COLOR -ffunction-sections -Wl,--gc-sections \
    -I"$out" -I"$sim" -I"$sim/avr" -Isrc/firmware/Input "${sources[@]}" \
    emulator/tests/adapter/test_firmware.c -lm -pthread -o "$out/adapter-test"
"$out/adapter-test" "$2"
