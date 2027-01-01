#include "compiler_factory.hpp"
#include "engine_factory.hpp"
#include "orchestrator.hpp"
#include "target_type.hpp"
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <pybind11/stl/filesystem.h>

namespace py = pybind11;

PYBIND11_MODULE(_core, m)
{
    py::enum_<common::TargetType>(m, "TargetType")
        .value("Executable", common::TargetType::Executable)
        .value("Library", common::TargetType::Library);

    py::enum_<orchestrator::CompilerType>(m, "CompilerType")
        .value("Gcc", orchestrator::CompilerType::Gcc)
        .value("Clang", orchestrator::CompilerType::Clang);

    py::enum_<orchestrator::EngineType>(m, "EngineType").value("Makefile", orchestrator::EngineType::Makefile);

    py::class_<orchestrator::Orchestrator>(m, "BuildSystem")
        .def(py::init<>())
        .def("init_project", &orchestrator::Orchestrator::initProject, py::arg("cpp_standard"),
             py::arg("build_path") = "build")
        .def("create_target", &orchestrator::Orchestrator::createTarget, py::arg("name"), py::arg("type"),
             py::arg("sources"), py::arg("includes") = std::vector<std::filesystem::path>{},
             py::arg("dependencies") = std::vector<std::string>{},
             py::arg("system_libraries") = std::vector<std::string>{},
             py::arg("compile_flags") = std::vector<std::string>{}, py::arg("link_flags") = std::vector<std::string>{})
        .def("build", &orchestrator::Orchestrator::build)
        .def("set_compiler_type", &orchestrator::Orchestrator::setCompilerType, py::arg("type"))
        .def("set_engine_type", &orchestrator::Orchestrator::setEngineType, py::arg("type"));
}