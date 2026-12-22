# Install only the runtime payload. Guest ROMs, SD images, private settings,
# build objects and test products never enter the package.
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Windows packages require an x64 build")
endif()
find_package(Git QUIET)
set(PACKAGE_REVISION unknown)
set(PACKAGE_DIRTY unknown)
if(GIT_FOUND)
    execute_process(COMMAND "${GIT_EXECUTABLE}" rev-parse HEAD
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" OUTPUT_VARIABLE PACKAGE_REVISION
        OUTPUT_STRIP_TRAILING_WHITESPACE)
    execute_process(COMMAND "${GIT_EXECUTABLE}" status --porcelain
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" OUTPUT_VARIABLE PACKAGE_STATUS)
    if(PACKAGE_STATUS)
        set(PACKAGE_DIRTY yes)
    else()
        set(PACKAGE_DIRTY no)
    endif()
endif()
configure_file(package/build-info.txt.in build-info.txt @ONLY)
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/build-info.txt" DESTINATION .)
install(TARGETS jre8emu jre8emu-desktop RUNTIME DESTINATION .)
install(FILES package/README.md DESTINATION .)
install(FILES package/run.ps1 DESTINATION .)
install(FILES package/settings.example.ini DESTINATION emulator)
install(FILES ../scripts/create_sd_image.ps1 DESTINATION scripts)
install(FILES ../THIRD_PARTY.md DESTINATION .)
install(FILES README.md DESTINATION emulator)
install(FILES docs/ACCURACY.md docs/DEVICE_REFERENCES.md docs/WORK_STATUS.md docs/DELIVERY.md
    docs/CPU_SELECTION.md docs/CPU_CONFORMANCE.md docs/TERMINAL.md docs/INPUT_BINDINGS.md DESTINATION emulator/docs)
install(FILES third_party/chips/LICENSE third_party/chips/README.md
    third_party/chips/w65c02.h third_party/chips/z80.h DESTINATION emulator/third_party/chips)
install(FILES third_party/vera-reference/LICENSE third_party/vera-reference/README.md
    DESTINATION emulator/third_party/vera-reference)

set(CPACK_GENERATOR ZIP)
set(CPACK_PACKAGE_NAME jre8emu)
set(CPACK_PACKAGE_VENDOR JRE8BOS)
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_FILE_NAME "jre8emu-${PROJECT_VERSION}-windows-x64")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)
include(CPack)
