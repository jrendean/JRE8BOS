#!/bin/sh
# CMake owns source lists and tests on every host.
set -eu
emu_root=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
build_root="$emu_root/../output/emulator/posix"
case "${1:-}" in
    '') ;;
    --test) ;;
    *) echo 'Usage: sh emulator/build.sh [--test]' >&2; exit 2 ;;
esac
cmake -S "$emu_root" -B "$build_root" -DCMAKE_BUILD_TYPE=Release -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build "$build_root" --parallel
if [ "${1:-}" = --test ]; then
    ctest --test-dir "$build_root" --output-on-failure
fi
