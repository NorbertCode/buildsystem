#pragma once
#include "dependency_graph.hpp"
#include "sort_algorithm.hpp"
#include <vector>

namespace graphgenerator
{

/**
 * @brief Structure that represents a result of topological sorting.
 *
 * @param sorted_nodes Vector of already sorted nodes.
 * @param has_cycle Boolean that signals if cycle was detected.
 * In that case, sorted_nodes only have those nodes that were sorted before detecting the cycle.
 */
struct SortResult
{
    std::vector<NodeId> sorted_nodes;
    bool has_cycle = false;
};

/**
 * @brief Implementation of Kahn's topological sorting algorithm with cycle detection.
 * @return SortResult structure.
 * @warning Do not use by itself - get access via sortNodes() function.
 */
[[nodiscard]] SortResult kahnSort(DependencyGraph const& graph);

/**
 * @brief A unified sorting function that allows for choosing which topological sort to use
 * @return SortResult structure.
 */
[[nodiscard]] SortResult sortNodes(DependencyGraph const& graph, SortAlgorithm algorithm = SortAlgorithm::Kahn);

/**
 * @brief Function that reorders vector of TargetNodes accordingingly to topological sorting result.
 * @return Ordered targets list
 */
[[nodiscard]] std::vector<TargetNode> reorderTargets(std::vector<TargetNode>& targets,
                                                     std::vector<NodeId> const& order);

} // namespace graphgenerator