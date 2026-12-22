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
    src/core/hash.c
    src/core/file.c
    src/core/state.c
    src/core/snapshot.c
    src/core/debug.c
    src/core/replay.c
    src/cpu/w65c02.c
    src/cpu/cpu.c
    src/cpu/z80.c
    src/machines/board.c
    src/devices/mmu.c)
target_sources(jre8emu_core PRIVATE src/devices/uart.c)
target_sources(jre8emu_core PRIVATE src/devices/vera.c src/devices/sd.c)
target_sources(jre8emu_core PRIVATE src/devices/gpio.c src/devices/rtc.c)
target_sources(jre8emu_core PRIVATE src/devices/video.c src/devices/lcd.c src/core/host_input.c)
target_sources(jre8emu_core PRIVATE src/devices/audio.c)
target_include_directories(jre8emu_core PUBLIC include)
if(MSVC)
    target_compile_options(jre8emu_core PRIVATE /W4 /WX)
else()
    target_compile_options(jre8emu_core PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_executable(jre8emu src/frontend/headless/main.c)
target_link_libraries(jre8emu PRIVATE jre8emu_core)
add_executable(jre8emu_app_tests tests/test_vera_apps.c)
target_link_libraries(jre8emu_app_tests PRIVATE jre8emu_core)
if(WIN32)
    add_executable(jre8emu-desktop WIN32 src/frontend/desktop/main.c src/frontend/desktop/audio_win32.c src/frontend/desktop/settings.c)
    target_link_libraries(jre8emu-desktop PRIVATE jre8emu_core user32 gdi32 winmm comdlg32)
    if(MSVC)
        target_compile_options(jre8emu-desktop PRIVATE /W4 /WX)
        target_link_options(jre8emu-desktop PRIVATE /ENTRY:mainCRTStartup)
    endif()
endif()
include(CTest)
if(BUILD_TESTING)
    add_executable(jre8emu_snapshot_tests tests/test_snapshot.c)
    target_link_libraries(jre8emu_snapshot_tests PRIVATE jre8emu_core)
    add_test(NAME snapshots COMMAND jre8emu_snapshot_tests)
    add_executable(jre8emu_sd_driver_tests tests/test_sd_driver.c
        ../src/drivers/driver_vera_sd.c ../src/drivers/driver_vera_sd_write.c)
    target_include_directories(jre8emu_sd_driver_tests PRIVATE ../src/include)
    add_test(NAME sd_driver_errors COMMAND jre8emu_sd_driver_tests)
    if(WIN32)
        add_executable(jre8emu_settings_tests tests/test_settings_win32.c src/frontend/desktop/settings.c)
        target_link_libraries(jre8emu_settings_tests PRIVATE user32 comdlg32 gdi32)
        add_test(NAME desktop_settings COMMAND jre8emu_settings_tests)
    endif()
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
    add_executable(jre8emu_presentation_tests tests/test_presentation.c)
    target_link_libraries(jre8emu_presentation_tests PRIVATE jre8emu_core)
    add_test(NAME presentation COMMAND jre8emu_presentation_tests)
    add_executable(jre8emu_vera_timing_tests tests/test_vera_timing.c)
    target_link_libraries(jre8emu_vera_timing_tests PRIVATE jre8emu_core)
    add_test(NAME vera_timing COMMAND jre8emu_vera_timing_tests)
    add_test(NAME profile_6502 COMMAND jre8emu --machine 6502)
    add_test(NAME profile_z80 COMMAND jre8emu --machine z80)
    add_test(NAME reject_unknown_profile COMMAND jre8emu --machine invalid)
    set_tests_properties(reject_unknown_profile PROPERTIES WILL_FAIL TRUE)
endif()
