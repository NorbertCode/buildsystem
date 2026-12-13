#include "dependency_graph.hpp"
#include "lexer/lexer.hpp"
#include "topologicalsort/topological_sort.hpp"
#include <algorithm>
#include <cstddef>
#include <iterator>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace graphgenerator
{
void DependencyGraph::addNode(std::string_view target_name)
{
    if (name_to_index_.contains(target_name))
    {
        return;
    }
    NodeId index = in_degrees_.size();
    name_to_index_.emplace(target_name, index);
    in_degrees_.push_back(0);
    dependents_.emplace_back();
}

void DependencyGraph::addDependency(std::string_view prerequisite_name, std::string_view dependent_name)
{
    if (prerequisite_name == dependent_name)
    {
        return;
    }

    auto const p_iterator = name_to_index_.find(prerequisite_name);
    auto const d_iterator = name_to_index_.find(dependent_name);

    if (p_iterator == name_to_index_.end() || d_iterator == name_to_index_.end())
    {
        return;
    }

    auto& node_dependents = dependents_[p_iterator->second];
    if (std::ranges::find(node_dependents, d_iterator->second) != node_dependents.end())
    {
        return;
    }

    dependents_[p_iterator->second].push_back(d_iterator->second);
    ++in_degrees_[d_iterator->second];
}

int DependencyGraph::getNodeInDegree(NodeId target_index) const
{
    return in_degrees_[target_index];
}

std::span<const NodeId> DependencyGraph::getNodeDependents(NodeId target_index) const
{
    return dependents_[target_index];
}

size_t DependencyGraph::getNodeCount() const
{
    return in_degrees_.size();
}

std::vector<TargetNode> processDependencyGraph(std::vector<TargetNode>& targets_list, SortAlgorithm algorithm)
{
    DependencyGraph graph;
    for (auto const& target : targets_list)
    {
        graph.addNode(target.name);
    }

    for (auto& target : targets_list)
    {
        for (auto const& source : target.sources)
        {
            std::string source_content = readFile(source);
            auto found_includes = scanIncludes(source_content);
            target.includes.reserve(target.includes.size() + found_includes.size());
            std::ranges::move(found_includes, std::back_inserter(target.includes));
        }

        for (auto const& include_path : target.includes)
        {
            std::string prerequisite = include_path.filename().string();
            graph.addDependency(prerequisite, target.name);
        }
    }

    auto targets_order = sortNodes(graph, algorithm);
    if (targets_order.has_cycle)
    {
        throw std::runtime_error("Cycle detected in graph structure.");
    }

    return reorderTargets(targets_list, targets_order.sorted_nodes);
}

} // namespace graphgenerator