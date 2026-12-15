#pragma once
#include "build_target.hpp"
#include "dependency_graph.hpp"
#include "engine/abstract_engine.hpp"
#include "target_type.hpp"
#include <filesystem>
#include <memory>
#include <ostream>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace orchestrator
{
struct TargetData
{
    std::string name;
    common::TargetType type;
    std::vector<std::filesystem::path> sources;
    std::vector<std::filesystem::path> includes;
    std::vector<std::string> dependency_names;
    std::vector<std::string> system_libraries;
    std::vector<std::string> compile_flags;
    std::vector<std::string> link_flags;
};

class Orchestrator
{
  public:
    void initProject(std::string_view cpp_standard, std::string_view build_path, std::ostream& output);

    void createTarget(std::string name, common::TargetType type, std::vector<std::filesystem::path> sources,
                      std::vector<std::filesystem::path> includes, std::vector<std::string> dependencies,
                      std::vector<std::string> system_libraries, std::vector<std::string> compile_flags,
                      std::vector<std::string> link_flags);

    void build();

  private:
    graphgenerator::DependencyGraph dag_;
    std::unique_ptr<buildengine::AbstractEngine> engine_;

    std::vector<TargetData> targets_;
    std::vector<buildengine::BuildTarget> build_targets_;

    void setupDependencyGraph(std::span<TargetData const> targets);
    void setupBuildTargets(std::span<TargetData const> targets);
};
} // namespace orchestrator