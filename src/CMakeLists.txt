add_executable(
    buildsystem
    main.cpp
)

add_subdirectory(buildengine)
add_subdirectory(graphgenerator)
add_subdirectory(common)
add_subdirectory(orchestrator)

target_link_libraries(buildsystem PRIVATE warnings sanitizers)