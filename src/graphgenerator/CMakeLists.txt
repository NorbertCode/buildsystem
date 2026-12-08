add_library(
    graphgenerator
    dag.cpp
    topological_sort.cpp
)

target_link_libraries(graphgenerator PRIVATE warnings sanitizers coverage)

target_include_directories(graphgenerator PUBLIC ${CMAKE_SOURCE_DIR}/src ${CMAKE_CURRENT_SOURCE_DIR})