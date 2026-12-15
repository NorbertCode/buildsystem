find_package(pybind11 CONFIG REQUIRED)

pybind11_add_module(_core MODULE
    _core.cpp
)

target_link_libraries(_core PRIVATE orchestrator)

install(TARGETS _core DESTINATION buildsystem)