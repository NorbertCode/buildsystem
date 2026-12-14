#include "topological_sort.hpp"
#include "dependency_graph.hpp"
#include <cstddef>
#include <queue>
#include <stdexcept>
#include <utility>
#include <vector>

namespace graphgenerator
{
SortResult sortNodes(DependencyGraph const& graph, SortAlgorithm algorithm)
{
    switch (algorithm)
    {
    case SortAlgorithm::Kahn:
        return kahnSort(graph);
    }

    // Maybe later add custom exception if there is need for it.
    throw std::invalid_argument("Unknown topological sort algorithm");
}

SortResult kahnSort(DependencyGraph const& graph)
{
    std::size_t const node_count = graph.getNodeCount();

    std::vector<int> in_degrees(node_count, 0);
    std::queue<NodeId> ready_queue;

    for (NodeId id = 0; id < node_count; ++id)
    {
        in_degrees[id] = graph.getNodeInDegree(id);
        if (in_degrees[id] == 0)
        {
            ready_queue.push(id);
        }
    }

    std::vector<NodeId> sorted_nodes;
    sorted_nodes.reserve(node_count);

    while (!ready_queue.empty())
    {
        NodeId const current = ready_queue.front();
        ready_queue.pop();
        sorted_nodes.push_back(current);

        for (NodeId const dependent_id : graph.getNodeDependents(current))
        {
            --in_degrees[dependent_id];
            if (in_degrees[dependent_id] == 0)
            {
                ready_queue.push(dependent_id);
            }
        }
    }

    if (sorted_nodes.size() != node_count)
    {
        return SortResult{.sorted_nodes = std::move(sorted_nodes), .has_cycle = true};
    }

    return SortResult{.sorted_nodes = std::move(sorted_nodes)};
}

std::vector<TargetNode> reorderTargets(std::vector<TargetNode>& targets, std::vector<NodeId> const& order)
{
    std::vector<TargetNode> ordered;
    ordered.reserve(order.size());

    for (auto const idx : order)
    {
        ordered.push_back(std::move(targets[idx]));
    }

    return ordered;
}

} // namespace graphgenerator