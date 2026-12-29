add_library(
    orchestrator
    orchestrator.cpp
    compiler_factory.cpp
    engine_factory.cpp
)

target_link_libraries(
    orchestrator
    PUBLIC common buildengine graphgenerator
    PRIVATE warnings sanitizers coverage
)

target_include_directories(buildengine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})