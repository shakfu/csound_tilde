# csnd_code: editor for [csound~] on mxcode.
# Links neither Csound nor MSP: it emits orc, score and csd messages.
file(GLOB CSND_CODE_TESTS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tests/*_test.cpp)
mxcode_add_external(
    SOURCES csnd_code.cpp
    CORE_SOURCES csnd_syntax.cpp
    GRAMMARS ${CMAKE_CURRENT_SOURCE_DIR}/../../thirdparty/tree-sitter-csound/src
    TESTS ${CSND_CODE_TESTS})
