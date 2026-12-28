add_library(
    common
    file_manager.cpp
)

target_include_directories(common PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(common PRIVATE warnings sanitizers)