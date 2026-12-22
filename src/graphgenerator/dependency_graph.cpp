#include "dependency_graph.hpp"
#include <algorithm>
#include <cstddef>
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

std::span<NodeId const> DependencyGraph::getNodeDependents(NodeId target_index) const
{
    return dependents_[target_index];
}

size_t DependencyGraph::getNodeCount() const
{
    return in_degrees_.size();
}

} // namespace graphgenerator