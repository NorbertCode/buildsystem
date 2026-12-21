#pragma once
#include "build_target.hpp"
#include "dependency_graph.hpp"
#include "engine/abstract_engine.hpp"
#include "target_type.hpp"
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace orchestrator
{
/**
 * @brief A connection between graphgenerator and buildengine.
 *
 * Provides an interface for defining the project structure and building the project.
 */
class Orchestrator
{
  public:
    /**
     * @brief Initialize the build system. **Must** be called before build().
     *
     * @param cpp_standard Used C++ standard, like "c++20" or "c++17".
     * @param build_path Path where the build files will be created.
     */
    void initProject(std::string_view cpp_standard, std::string_view build_path);

    /**
     * @brief Adds a target to the project structure.
     */
    void createTarget(std::string name, common::TargetType type, std::vector<std::filesystem::path> sources,
                      std::vector<std::filesystem::path> includes, std::vector<std::string> dependencies,
                      std::vector<std::string> system_libraries, std::vector<std::string> compile_flags,
                      std::vector<std::string> link_flags);

    /**
     * @brief Performs the actual building process.
     * @warning The project structure must be fully defined before calling this.
     */
    void build();

    /**
     * @brief Function that reorders vector of TargetData accordingingly to topological sorting result.
     *
     */
    static void reorderTargets(std::vector<graphgenerator::TargetData>& targets,
                               std::vector<graphgenerator::NodeId> const& order);

  private:
    graphgenerator::DependencyGraph dag_;
    std::unique_ptr<buildengine::AbstractEngine> engine_;

    std::vector<graphgenerator::TargetData> targets_;
    std::vector<buildengine::BuildTarget> build_targets_;

    void setupDependencyGraph(std::span<graphgenerator::TargetData const> targets);
    void setupBuildTargets(std::span<graphgenerator::TargetData const> targets);
};
} // namespace orchestrator