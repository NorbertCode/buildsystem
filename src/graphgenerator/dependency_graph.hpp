#pragma once
#include "target_type.hpp"
#include <cstddef>
#include <filesystem>
#include <span>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace graphgenerator
{
using NodeId = std::size_t;

/**
 * @brief Lightweight data structure that holds information about given build target passed from the Python
 * configuration. Contains target's name, type, sources, includes, libraries, dependencies and flags for compiler.
 *
 * Used by DependencyGraph to create a dependency graph of given project.
 * Later in the build system pipeline, it is converted into buildengine::BuildTarget, which stores the same information,
 * but adds new methods needed in buildengine component.
 *
 * That's why lightweight representation was needed, to create the dependency graph and handle data from Python
 * configuration without messing up project architecture.
 */
struct TargetData
{
    std::string name;
    common::TargetType type;
    std::vector<std::filesystem::path> sources;
    std::vector<std::filesystem::path> includes;
    std::vector<std::string> dependency_names; ///< Raw names of dependencies.
    std::vector<std::string> system_libraries;
    std::vector<std::string> compile_flags;
    std::vector<std::string> link_flags;
};

/**
 * @brief Dependency graph of the building project made of its listed targets.
 *
 * Contains list of names of nodes (TargetData's), its dependencies and number of how many targets prerequisite it.
 * Each node is attached to an index number, based on the order of addition to the graph.
 */
class DependencyGraph
{
  public:
    /**
     * @brief Adds given TargetData name to a graph. It is only based on strings, in order to
     * make graph structure lightweight and easy to sort topologically.
     * @warning This method is sesnsitive to given strings - one typo and there will be a corrupted node down in the
     * line.
     */
    void addNode(std::string_view target_name);
    /**
     * @brief Adds a dependency between the dependent and prerequisite.
     * Adds an index of the dependent to the list of dependents of prerequisite and increases in degree of the dependent
     * by one.
     * @warning This method is sesnsitive to given strings - one typo and no dependency will be defined.
     */
    void addDependency(std::string_view prerequisite_name, std::string_view dependent_name);

    /// @name Getters
    /// @{
    /**
     * @return Number of how many targets prerequisite given target.
     */
    [[nodiscard]] int getNodeInDegree(NodeId target_index) const;
    /**
     * @return List of indexes of nodes that depend on given target.
     */
    [[nodiscard]] std::span<const NodeId> getNodeDependents(NodeId target_index) const;
    /**
     * @return Number of unique nodes listed in name_to_index_.
     */
    [[nodiscard]] size_t getNodeCount() const;
    /// @}

  private:
    std::vector<std::vector<NodeId>> dependents_;
    std::unordered_map<std::string_view, NodeId> name_to_index_;
    std::vector<int> in_degrees_;
};

/**
 * @brief Function that processes creation and sorting of a dependency graph.
 *
 * Executes all components from graphgenrator in a strict order.
 * @param targets_list Vector of given TargetNodes from python config.
 * @param dependencies_list Vector of dependencies between targets given by the Python config.
 * @param algorithm Determines which algorithm will be used in topological sort - Kahn is used by default.
 */
// [[nodiscard]] std::vector<TargetNode> processDependencyGraph(
//     std::vector<TargetNode>& targets_list, std::vector<std::pair<std::string_view, std::string_view>>
//     dependencies_list, SortAlgorithm algorithm = SortAlgorithm::Kahn);

} // namespace graphgenerator