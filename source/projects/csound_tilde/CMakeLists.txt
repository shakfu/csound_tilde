# csound~: Csound 7 in an MSP object.
# macOS: links the Csound 7 framework from vendor/ (source/scripts/vendor_csound7.py)
# and embeds it in csound~.mxo/Contents/Frameworks.
# Windows: links a Csound 7 install at CSOUND_ROOT.

include(${CMAKE_CURRENT_SOURCE_DIR}/../../max-sdk-base/script/max-pretarget.cmake)
# max-pretarget forces 10.11; the Csound 7 framework needs 12.0.
set(CMAKE_OSX_DEPLOYMENT_TARGET 12.0 CACHE STRING "Minimum macOS version" FORCE)

set(SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)
file(GLOB PROJECT_SRC CONFIGURE_DEPENDS ${SRC_DIR}/*.cpp)
if(WIN32)
    list(APPEND PROJECT_SRC ${SRC_DIR}/dllmain_win.c)
endif()

add_library(${PROJECT_NAME} MODULE ${PROJECT_SRC})
target_include_directories(${PROJECT_NAME} PRIVATE
    ${SRC_DIR}
    "${MAX_SDK_INCLUDES}"
    "${MAX_SDK_MSP_INCLUDES}"
    "${MAX_SDK_JIT_INCLUDES}"
)
# cs_float is double, the Csound 7 default.
target_compile_definitions(${PROJECT_NAME} PRIVATE USE_DOUBLE)

if(APPLE)
    set(CSOUND7_VENDOR ${CMAKE_SOURCE_DIR}/vendor)
    set(CSOUND7_FRAMEWORK ${CSOUND7_VENDOR}/CsoundLib64.framework)
    if(NOT EXISTS ${CSOUND7_FRAMEWORK})
        find_package(Python3 REQUIRED COMPONENTS Interpreter)
        execute_process(
            COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/source/scripts/vendor_csound7.py
            RESULT_VARIABLE VENDOR_RESULT)
        if(NOT VENDOR_RESULT EQUAL 0)
            message(FATAL_ERROR "source/scripts/vendor_csound7.py failed")
        endif()
    endif()

    target_include_directories(${PROJECT_NAME} PRIVATE ${CSOUND7_FRAMEWORK}/Headers)
    target_compile_definitions(${PROJECT_NAME} PRIVATE MACOSX)
    target_link_options(${PROJECT_NAME} PRIVATE -F${CSOUND7_VENDOR})
    target_link_libraries(${PROJECT_NAME} PRIVATE
        "-framework CsoundLib64"
        "-framework CoreFoundation"
        "-framework CoreServices")
    set_target_properties(${PROJECT_NAME} PROPERTIES
        BUILD_RPATH "@loader_path/../Frameworks"
        INSTALL_RPATH "@loader_path/../Frameworks"
        XCODE_ATTRIBUTE_LD_RUNPATH_SEARCH_PATHS "@loader_path/../Frameworks")

elseif(WIN32)
    set(CSOUND_ROOT "C:/Program Files/Csound7_x64" CACHE PATH "Csound 7 install")
    find_library(CSOUND_LIBRARY NAMES csound7_64 csound64
        PATHS ${CSOUND_ROOT}/lib ${CSOUND_ROOT}/lib64 REQUIRED NO_DEFAULT_PATH)
    target_include_directories(${PROJECT_NAME} PRIVATE ${CSOUND_ROOT}/include/csound)
    target_compile_definitions(${PROJECT_NAME} PRIVATE WIN_VERSION WIN_EXT_VERSION _WINDOWS NOMINMAX)
    target_link_libraries(${PROJECT_NAME} PRIVATE ${CSOUND_LIBRARY})

else()
    message(FATAL_ERROR "can only build on macOS or Windows")
endif()

include(${CMAKE_CURRENT_SOURCE_DIR}/../../max-sdk-base/script/max-posttarget.cmake)

if(APPLE)
    # After max-posttarget's PkgInfo copy: embed the framework, then sign the bundle.
    set(MXO "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/${${PROJECT_NAME}_EXTERN_OUTPUT_NAME}.mxo")
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND rm -rf "${MXO}/Contents/Frameworks/CsoundLib64.framework"
        COMMAND mkdir -p "${MXO}/Contents/Frameworks"
        COMMAND ditto "${CSOUND7_FRAMEWORK}" "${MXO}/Contents/Frameworks/CsoundLib64.framework"
        COMMAND codesign --force --sign - "${MXO}"
        VERBATIM
        COMMENT "Embed CsoundLib64.framework")
endif()

# Max-independent unit tests: make test.
add_executable(csound_tilde_tests tests/main.cpp tests/seqfile_test.cpp tests/argscan_test.cpp
    tests/midiout_test.cpp ${SRC_DIR}/seqfile.cpp ${SRC_DIR}/argscan.cpp)
target_include_directories(csound_tilde_tests PRIVATE ${SRC_DIR})
set_target_properties(csound_tilde_tests PROPERTIES
    CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
add_test(NAME csound_tilde_tests COMMAND csound_tilde_tests)

if(APPLE)
    # The Csound 7 calls csound~ makes, against the vendored framework.
    add_executable(csound7_tests tests/main.cpp tests/csound7_test.cpp)
    target_include_directories(csound7_tests PRIVATE ${CSOUND7_FRAMEWORK}/Headers)
    target_compile_definitions(csound7_tests PRIVATE USE_DOUBLE CSOUND_TILDE_ROOT="${CMAKE_SOURCE_DIR}")
    target_link_options(csound7_tests PRIVATE -F${CSOUND7_VENDOR})
    target_link_libraries(csound7_tests PRIVATE "-framework CsoundLib64")
    set_target_properties(csound7_tests PROPERTIES
        CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
        BUILD_RPATH ${CSOUND7_VENDOR}
        XCODE_ATTRIBUTE_LD_RUNPATH_SEARCH_PATHS ${CSOUND7_VENDOR})
    add_test(NAME csound7_tests COMMAND csound7_tests)
endif()
