include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
    SYSTEM
)

# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

set_target_properties(gtest gtest_main gmock gmock_main PROPERTIES EXPORT_COMPILE_COMMANDS OFF)

add_executable(
    tests
    buildengine/test_build_target.cpp
    buildengine/compiler/test_gcc_compiler.cpp
    buildengine/engine/test_makefile_engine.cpp
    graphgenerator/test_dependency_graph.cpp
    graphgenerator/test_topological_sort.cpp
    graphgenerator/test_lexer.cpp
    common/test_file_manager.cpp
    orchestrator/test_orchestrator.cpp
    orchestrator/test_compiler_factory.cpp
    orchestrator/test_engine_factory.cpp
)

target_link_libraries(
    tests 
    PRIVATE
    gtest
    gtest_main
    warnings
    sanitizers
    buildengine
    graphgenerator
    orchestrator
)

target_include_directories(tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

include(GoogleTest)
gtest_discover_tests(tests)