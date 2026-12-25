# Install only the runtime payload. Guest ROMs, SD images, private settings,
# build objects and test products never enter the package.
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Windows packages require an x64 build")
endif()
set(PACKAGE_REVISION "${EMU_SOURCE_REVISION}")
set(PACKAGE_DIRTY "${EMU_SOURCE_DIRTY}")
configure_file(package/build-info.txt.in build-info.txt @ONLY)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/build-info.txt" DESTINATION .)
install(TARGETS jre8emu jre8emu-desktop RUNTIME DESTINATION .)
install(FILES package/README.md DESTINATION .)
install(FILES package/run.ps1 DESTINATION .)
install(FILES package/settings.example.ini DESTINATION emulator)
install(FILES ../scripts/build/create_sd_image.ps1 DESTINATION scripts/build)
install(FILES ../THIRD_PARTY.md ../LICENSE ../COPYRIGHT.md DESTINATION .)
install(FILES README.md DESTINATION emulator)
install(FILES docs/ACCURACY.md docs/DEVICE_REFERENCES.md docs/WORK_STATUS.md docs/DELIVERY.md
    docs/CPU_SELECTION.md docs/CPU_CONFORMANCE.md docs/TERMINAL.md docs/INPUT_BINDINGS.md
    docs/VECTOR_TESTS.md docs/ADAPTER_FIRMWARE.md docs/AUDIO_RTL.md docs/GRAPHICS_RTL.md
    docs/FX_RTL.md docs/R48_PROFILE.md docs/Z80_VERA_READS.md DESTINATION emulator/docs)
install(FILES third_party/chips/LICENSE third_party/chips/README.md
    third_party/chips/w65c02.h third_party/chips/z80.h DESTINATION emulator/third_party/chips)
install(FILES third_party/vera-reference/LICENSE third_party/vera-reference/README.md
    DESTINATION emulator/third_party/vera-reference)

install(FILES third_party/adafruit-font/LICENSE third_party/adafruit-font/README.md
    third_party/adafruit-font/glcdfont.c DESTINATION emulator/third_party/adafruit-font)

set(CPACK_GENERATOR ZIP)
set(CPACK_PACKAGE_NAME jre8emu)
set(CPACK_PACKAGE_VENDOR JRE8BOS)
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_FILE_NAME "jre8emu-${PROJECT_VERSION}-windows-x64")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)
include(CPack)
