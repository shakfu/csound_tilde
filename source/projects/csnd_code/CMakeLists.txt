# csnd_code: in-patch Csound editor for [csound~], tree-sitter highlighting.
# Links neither Csound nor MSP: it emits orc / score / csd messages.
# platform/: *.mm on macOS (AppKit), *_win.cpp on Windows (Win32, Max dialogs).

include(${CMAKE_CURRENT_SOURCE_DIR}/../../max-sdk-base/script/max-pretarget.cmake)
# max-pretarget forces 10.11; csound~ needs 12.0, and the save panel's UTType 11.0.
set(CMAKE_OSX_DEPLOYMENT_TARGET 12.0 CACHE STRING "Minimum macOS version" FORCE)

if (MSVC)
    # /utf-8: sources and strings are UTF-8. NOMINMAX: <windows.h>, pulled in by
    # the Max SDK, otherwise defines min/max macros that break std::min/std::max.
    # _CRT_SECURE_NO_WARNINGS: getenv; the SDK defines it after <stdlib.h>.
    set(CSND_CODE_WARN /W3 /utf-8)
    set(CSND_CODE_DEFS NOMINMAX _CRT_SECURE_NO_WARNINGS)
    # /W0, not /w: the generator maps /W0 onto the warning level, so it does
    # not trip D9025 (overriding '/W1').
    set(CSND_CODE_QUIET /W0 /utf-8)
else ()
    set(CSND_CODE_WARN -Wall -Wextra -Wno-unused-parameter)
    set(CSND_CODE_DEFS)
    set(CSND_CODE_QUIET -w)
endif ()

set(TS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/tree-sitter/lib)
set(TS_CSOUND_DIR ${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/tree-sitter-csound/src)

# Vendored C sources, warnings off.
add_library(csnd_code_treesitter STATIC
    ${TS_DIR}/src/lib.c
    ${TS_CSOUND_DIR}/parser.c
)
target_include_directories(csnd_code_treesitter
    PUBLIC ${TS_DIR}/include
    PRIVATE ${TS_DIR}/src ${TS_CSOUND_DIR})
target_compile_options(csnd_code_treesitter PRIVATE ${CSND_CODE_QUIET})
# Keep tree_sitter_csound out of the DLL exports on Windows; ext_main is the only one.
target_compile_definitions(csnd_code_treesitter PRIVATE TREE_SITTER_HIDE_SYMBOLS)
set_target_properties(csnd_code_treesitter PROPERTIES C_STANDARD 11 POSITION_INDEPENDENT_CODE ON)

# Headless core, shared by the external and the tests.
file(GLOB CSND_CODE_CORE_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/core/*.cpp)
add_library(csnd_code_core STATIC csnd_syntax.cpp ${CSND_CODE_CORE_SOURCES})
target_include_directories(csnd_code_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(csnd_code_core PUBLIC csnd_code_treesitter)
set_target_properties(csnd_code_core PROPERTIES
    CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON POSITION_INDEPENDENT_CODE ON)
target_compile_options(csnd_code_core PRIVATE ${CSND_CODE_WARN})
target_compile_definitions(csnd_code_core PUBLIC ${CSND_CODE_DEFS})

file(GLOB CSND_CODE_MAX_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/csnd_code*.cpp)
if (APPLE)
    # ObjC++ compiled as CXX: the Xcode generator finds no OBJCXX compiler.
    file(GLOB CSND_CODE_PLATFORM_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/platform/*.mm)
    set_source_files_properties(${CSND_CODE_PLATFORM_SOURCES} PROPERTIES
        LANGUAGE CXX COMPILE_OPTIONS "-xobjective-c++")
else ()
    file(GLOB CSND_CODE_PLATFORM_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/platform/*_win.cpp)
endif ()
add_library(${PROJECT_NAME} MODULE
    ${CSND_CODE_MAX_SOURCES}
    ${CSND_CODE_PLATFORM_SOURCES}
    # UI boxes need the symbols jpatcher_syms_init() fills.
    "${MAX_SDK_INCLUDES}/common/jpatcher_syms.c")
target_include_directories(${PROJECT_NAME} PRIVATE "${MAX_SDK_INCLUDES}")
set_target_properties(${PROJECT_NAME} PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
if (MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE ${CSND_CODE_WARN})
    target_link_libraries(${PROJECT_NAME} PRIVATE csnd_code_core user32)
else ()
    # The `(method)` casts of class_addmethod trip -Wcast-function-type-mismatch.
    target_compile_options(${PROJECT_NAME} PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:${CSND_CODE_WARN} -Wno-cast-function-type-mismatch>)
    target_link_libraries(${PROJECT_NAME} PRIVATE
        csnd_code_core
        "-framework AppKit"
        "-weak_framework UniformTypeIdentifiers"
        # Export only the entry point: vendored symbols stay private.
        "-Wl,-exported_symbol,_ext_main"
        # Resolved by Max at load; missing from this SDK's max-linker-flags.txt.
        "-Wl,-U,_jpopupmenu_addseparator")
endif ()
include(${CMAKE_CURRENT_SOURCE_DIR}/../../max-sdk-base/script/max-posttarget.cmake)

file(GLOB CSND_CODE_TESTS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tests/*_test.cpp)
add_executable(csnd_code_tests tests/main.cpp ${CSND_CODE_TESTS})
target_link_libraries(csnd_code_tests PRIVATE csnd_code_core)
target_compile_options(csnd_code_tests PRIVATE ${CSND_CODE_WARN})
set_target_properties(csnd_code_tests PROPERTIES
    CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
add_test(NAME csnd_code_tests COMMAND csnd_code_tests)
