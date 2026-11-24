#!/bin/sh
# Minimal POSIX fallback when CMake is unavailable. Run: sh emulator/build.sh
set -eu
emu_root=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
build_root="$emu_root/../output/emulator/posix"
mkdir -p "$build_root"
cd "$build_root"
for frontend in headless tests runtime uart devices z80 presentation vera_timing; do
    if [ "$frontend" = headless ]; then
        entry="$emu_root/src/frontend/headless/main.c"
        target=jre8emu
    elif [ "$frontend" = tests ]; then
        entry="$emu_root/tests/test_machine.c"
        target=jre8emu_tests
    elif [ "$frontend" = runtime ]; then
        entry="$emu_root/tests/test_runtime.c"
        target=jre8emu_runtime_tests
    elif [ "$frontend" = uart ]; then
        entry="$emu_root/tests/test_uart.c"
        target=jre8emu_uart_tests
    elif [ "$frontend" = devices ]; then
        entry="$emu_root/tests/test_devices.c"
        target=jre8emu_device_tests
    elif [ "$frontend" = z80 ]; then
        entry="$emu_root/tests/test_z80.c"
        target=jre8emu_z80_tests
    elif [ "$frontend" = presentation ]; then
        entry="$emu_root/tests/test_presentation.c"
        target=jre8emu_presentation_tests
    else
        entry="$emu_root/tests/test_vera_timing.c"
        target=jre8emu_vera_timing_tests
    fi
    "${CC:-cc}" -std=c11 -Wall -Wextra -Wpedantic -Werror \
        -I"$emu_root/include" "$emu_root/src/core/machine.c" \
        "$emu_root/src/machines/board.c" "$emu_root/src/devices/mmu.c" \
        "$emu_root/src/devices/uart.c" \
        "$emu_root/src/devices/vera.c" "$emu_root/src/devices/sd.c" \
        "$emu_root/src/devices/gpio.c" "$emu_root/src/devices/rtc.c" \
        "$emu_root/src/devices/video.c" "$emu_root/src/devices/lcd.c" "$emu_root/src/core/host_input.c" \
        "$emu_root/src/devices/audio.c" \
        "$emu_root/src/core/scheduler.c" "$emu_root/src/core/runner.c" \
        "$emu_root/src/core/rom.c" \
        "$emu_root/src/cpu/w65c02.c" \
        "$emu_root/src/cpu/cpu.c" "$emu_root/src/cpu/z80.c" \
        "$entry" -o "$target"
done
./jre8emu_tests
./jre8emu_runtime_tests
./jre8emu_uart_tests
./jre8emu_device_tests
./jre8emu_z80_tests
./jre8emu_presentation_tests
./jre8emu_vera_timing_tests
./jre8emu --machine 6502
./jre8emu --machine z80
if ./jre8emu --machine invalid; then
    echo 'Unknown profile was not rejected.' >&2
    exit 1
else
    status=$?
    [ "$status" -eq 2 ]
fi
