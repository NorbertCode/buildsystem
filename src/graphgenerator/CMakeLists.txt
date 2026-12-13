add_library(
    graphgenerator
    dependency_graph.cpp
    topological_sort.cpp
    lexer.cpp
)

target_link_libraries(graphgenerator
PUBLIC common
PRIVATE warnings sanitizers coverage)

target_include_directories(graphgenerator PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})