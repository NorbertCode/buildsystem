#pragma once

#include "dag.hpp"
#include <cstdint>
#include <vector>

namespace graphgenerator
{
enum class SortAlgorithm : std::uint8_t
{
    Kahn
    // Can add more if needed.
};

[[nodiscard]] std::vector<NodeId> kahnSort(DAG const& graph);

[[nodiscard]] std::vector<NodeId> sortNodes(DAG const& graph, SortAlgorithm algorithm = SortAlgorithm::Kahn);

} // namespace graphgenerator