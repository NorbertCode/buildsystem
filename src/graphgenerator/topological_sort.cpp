#include "topological_sort.hpp"
#include "dag.hpp"
#include <cstddef>
#include <queue>
#include <stdexcept>
#include <vector>

namespace graphgenerator
{
std::vector<NodeId> sortNodes(DAG const& graph, SortAlgorithm algorithm)
{
    switch (algorithm)
    {
    case SortAlgorithm::Kahn:
        return kahnSort(graph);
    }

    // Maybe later add custom exception if there is need for it.
    throw std::invalid_argument("Unknown topological sort algorithm");
}

std::vector<NodeId> kahnSort(DAG const& graph)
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
        throw std::runtime_error("Circular dependency detected");
    }

    return sorted_nodes;
}

} // namespace graphgenerator