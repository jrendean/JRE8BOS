cmake_minimum_required(VERSION 3.20)
project(jre8bos_emulator VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
if(MSVC)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
endif()
add_library(jre8emu_core STATIC
    src/core/machine.c
    src/core/scheduler.c
    src/core/runner.c
    src/core/rom.c
    src/cpu/w65c02.c
    src/cpu/cpu.c
    src/cpu/z80.c
    src/machines/board.c
    src/devices/mmu.c)
target_sources(jre8emu_core PRIVATE src/devices/uart.c)
target_sources(jre8emu_core PRIVATE src/devices/vera.c src/devices/sd.c)
target_sources(jre8emu_core PRIVATE src/devices/gpio.c src/devices/rtc.c)
target_include_directories(jre8emu_core PUBLIC include)
if(MSVC)
    target_compile_options(jre8emu_core PRIVATE /W4 /WX)
else()
    target_compile_options(jre8emu_core PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_executable(jre8emu src/frontend/headless/main.c)
target_link_libraries(jre8emu PRIVATE jre8emu_core)
include(CTest)
if(BUILD_TESTING)
    add_executable(jre8emu_tests tests/test_machine.c)
    target_link_libraries(jre8emu_tests PRIVATE jre8emu_core)
    add_test(NAME board_and_mmu COMMAND jre8emu_tests)
    add_executable(jre8emu_runtime_tests tests/test_runtime.c)
    target_link_libraries(jre8emu_runtime_tests PRIVATE jre8emu_core)
    add_test(NAME cpu_and_scheduler COMMAND jre8emu_runtime_tests)
    add_executable(jre8emu_uart_tests tests/test_uart.c)
    target_link_libraries(jre8emu_uart_tests PRIVATE jre8emu_core)
    add_test(NAME uart COMMAND jre8emu_uart_tests)
    add_executable(jre8emu_device_tests tests/test_devices.c)
    target_link_libraries(jre8emu_device_tests PRIVATE jre8emu_core)
    add_test(NAME devices COMMAND jre8emu_device_tests)
    add_executable(jre8emu_z80_tests tests/test_z80.c)
    target_link_libraries(jre8emu_z80_tests PRIVATE jre8emu_core)
    add_test(NAME z80 COMMAND jre8emu_z80_tests)
    add_test(NAME profile_6502 COMMAND jre8emu --machine 6502)
    add_test(NAME profile_z80 COMMAND jre8emu --machine z80)
    add_test(NAME reject_unknown_profile COMMAND jre8emu --machine invalid)
    set_tests_properties(reject_unknown_profile PROPERTIES WILL_FAIL TRUE)
endif()
