#include "orchestrator.hpp"
#include "compiler/abstract_compiler.hpp"
#include "compiler/gcc_compiler.hpp"
#include "dependency_graph.hpp"
#include "engine/abstract_engine.hpp"
#include "engine/makefile_engine.hpp"
#include "topologicalsort/topological_sort.hpp"
#include <cstddef>
#include <filesystem>
#include <iostream>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace orchestrator
{
void Orchestrator::initProject(std::string_view cpp_standard, std::string_view build_path)
{
    // TODO: Make it so the compiler and output stream are not hard-coded

    buildengine::CompilerConfig const compiler_config = {.cpp_standard = std::string(cpp_standard)};
    buildengine::EngineConfig const engine_config = {.build_path = build_path};

    std::unique_ptr<buildengine::AbstractCompiler> compiler =
        std::make_unique<buildengine::GccCompiler>(compiler_config);

    engine_ = std::make_unique<buildengine::MakefileEngine>(engine_config, std::move(compiler), std::cout);
}

void Orchestrator::createTarget(std::string name, common::TargetType type, std::vector<std::filesystem::path> sources,
                                std::vector<std::filesystem::path> includes, std::vector<std::string> dependencies,
                                std::vector<std::string> system_libraries, std::vector<std::string> compile_flags,
                                std::vector<std::string> link_flags)
{
    const graphgenerator::TargetData target = {.name = std::move(name),
                                               .type = type,
                                               .sources = std::move(sources),
                                               .includes = std::move(includes),
                                               .dependency_names = std::move(dependencies),
                                               .system_libraries = std::move(system_libraries),
                                               .compile_flags = std::move(compile_flags),
                                               .link_flags = std::move(link_flags)};

    targets_.emplace_back(target);
}

void Orchestrator::build()
{
    if (engine_ == nullptr)
    {
        throw std::runtime_error("Error: Project was not initialized before calling build().");
    }

    setupDependencyGraph(targets_);

    auto sort_result = graphgenerator::sortNodes(dag_);
    if (sort_result.has_cycle)
    {
        throw std::runtime_error("Error: Detected cyclic dependencies.");
    }

    reorderTargets(targets_, sort_result.sorted_nodes);
    setupBuildTargets(targets_);

    engine_->build(build_targets_);
}

void Orchestrator::setupDependencyGraph(std::span<graphgenerator::TargetData const> targets)
{
    for (auto const& target : targets)
    {
        dag_.addNode(target.name);
    }

    for (auto const& target : targets)
    {
        for (auto const& dependency : target.dependency_names)
        {
            dag_.addDependency(dependency, target.name);
        }
    }
}

void Orchestrator::setupBuildTargets(std::span<graphgenerator::TargetData const> targets)
{
    std::unordered_map<std::string_view, std::size_t> build_target_lut;

    build_targets_.reserve(targets.size());
    build_target_lut.reserve(targets.size());

    for (auto const& target : targets)
    {
        build_targets_.emplace_back(target.name, target.type, target.sources, target.includes, target.system_libraries,
                                    target.compile_flags, target.link_flags);

        build_target_lut.emplace(target.name, build_targets_.size() - 1);
    }

    for (size_t i = 0; i < targets.size(); ++i)
    {
        for (auto const& dependency : targets[i].dependency_names)
        {
            auto const dependency_index = build_target_lut.at(dependency);
            build_targets_[i].addDependency(build_targets_[dependency_index]);
        }
    }
}

void Orchestrator::reorderTargets(std::vector<graphgenerator::TargetData>& targets,
                                  std::vector<graphgenerator::NodeId> const& order)
{
    std::vector<graphgenerator::TargetData> ordered;
    ordered.reserve(order.size());

    for (auto const idx : order)
    {
        ordered.push_back(std::move(targets[idx]));
    }

    targets = ordered;
}
} // namespace orchestrator