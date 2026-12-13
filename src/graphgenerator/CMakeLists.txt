add_library(
    graphgenerator
    dependency_graph.cpp
    lexer/lexer.cpp
    topologicalsort/topological_sort.cpp
)

target_link_libraries(graphgenerator
PUBLIC common
PRIVATE warnings sanitizers coverage)

target_include_directories(graphgenerator PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})