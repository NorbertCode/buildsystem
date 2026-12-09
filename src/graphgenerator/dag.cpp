#include "dag.hpp"
#include <cstddef>
#include <vector>

namespace graphgenerator
{
void DAG::addNode(std::string const& target_name)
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

void DAG::addDependency(std::string const& prerequisite_name, std::string const& dependent_name)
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

    for (auto const dependent : dependents_[p_iterator->second])
    {
        if (dependent == d_iterator->second)
        {
            return;
        }
    }

    dependents_[p_iterator->second].push_back(d_iterator->second);
    ++in_degrees_[d_iterator->second];
}

int DAG::getNodeInDegree(NodeId target_index) const
{
    return in_degrees_[target_index];
}

std::vector<NodeId> const& DAG::getNodeDependents(NodeId target_index) const
{
    return dependents_[target_index];
}

size_t DAG::getNodeCount() const
{
    return in_degrees_.size();
}

} // namespace graphgenerator