find_package(Git QUIET)
set(EMU_SOURCE_REVISION unknown)
set(EMU_SOURCE_DIRTY unknown)
if(GIT_FOUND)
    execute_process(COMMAND "${GIT_EXECUTABLE}" rev-parse HEAD
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" OUTPUT_VARIABLE revision
        OUTPUT_STRIP_TRAILING_WHITESPACE RESULT_VARIABLE revision_result)
    if(revision_result EQUAL 0 AND revision MATCHES "^[0-9a-f]+$")
        set(EMU_SOURCE_REVISION "${revision}")
        execute_process(COMMAND "${GIT_EXECUTABLE}" status --porcelain
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" OUTPUT_VARIABLE source_status)
        if(source_status)
            set(EMU_SOURCE_DIRTY yes)
        else()
            set(EMU_SOURCE_DIRTY no)
        endif()
    endif()
endif()
configure_file(cmake/build_identity.h.in generated/build_identity.h @ONLY)
