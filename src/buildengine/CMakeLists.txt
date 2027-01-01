add_library(
    buildengine
    build_target.cpp
    compiler/gnu_style_compiler.cpp
    engine/makefile_engine.cpp
)

target_link_libraries(buildengine
PUBLIC common
PRIVATE warnings sanitizers coverage)

target_include_directories(buildengine PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}
)