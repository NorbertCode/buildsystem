add_executable(
    buildsystem
    main.cpp
)

add_subdirectory(buildengine)

target_link_libraries(buildsystem PRIVATE warnings sanitizers)