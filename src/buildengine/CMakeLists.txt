add_library(
    buildengine
    build_target.cpp
    compiler/gcc_compiler.cpp
    engine/makefile_engine.cpp
    lexer/lexer.cpp
)

target_link_libraries(buildengine
PUBLIC common
PRIVATE warnings sanitizers coverage)

target_include_directories(buildengine PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}
)