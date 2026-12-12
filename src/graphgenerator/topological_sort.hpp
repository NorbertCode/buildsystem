#pragma once

#include "dependency_graph.hpp"
#include <cstdint>
#include <vector>

namespace graphgenerator
{
enum class SortAlgorithm : std::uint8_t
{
    Kahn
    // Can add more if needed.
};

struct SortResult
{
    std::vector<NodeId> sorted_nodes;
    bool has_cycle = false;
};

[[nodiscard]] SortResult kahnSort(DependencyGraph const& graph);

[[nodiscard]] SortResult sortNodes(DependencyGraph const& graph, SortAlgorithm algorithm = SortAlgorithm::Kahn);

} // namespace graphgenerator