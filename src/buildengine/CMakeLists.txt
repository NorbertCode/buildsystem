add_library(
    buildengine
    build_target.cpp
    compiler/gcc_compiler.cpp
)

target_link_libraries(buildengine PRIVATE warnings sanitizers coverage)

target_include_directories(buildengine PUBLIC 
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/src
)