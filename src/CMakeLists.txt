add_executable(
    buildsystem
    main.cpp
)

add_subdirectory(buildengine)
add_subdirectory(graphgenerator)
add_subdirectory(common)

target_link_libraries(buildsystem PRIVATE warnings sanitizers)