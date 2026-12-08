#pragma once
#include "misc/build_target_type.hpp"
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

namespace graphgenerator
{

using NodeId = u_int32_t;

enum class SortAlgorithm : std::uint8_t;

struct TargetNode
{
    std::string name;
    buildengine::BuildTargetType type;
    std::vector<std::filesystem::path> sources;
    std::vector<std::filesystem::path> includes;
    std::vector<std::string> system_libraries;
    std::vector<std::string> compile_flags;
    std::vector<std::string> link_flags;
};

class DAG
{
  public:
    DAG() = default;

    void addNode(std::string const& target_name);
    void addDependency(std::string const& prerequisite_name, std::string const& dependent_name);

    int getNodeInDegree(NodeId target_index) const;
    std::vector<NodeId> const& getNodeDependents(NodeId target_index) const;
    size_t getNodeCount() const;

  private:
    std::vector<std::vector<NodeId>> dependents_;
    std::unordered_map<std::string, NodeId> name_to_index_;
    std::vector<int> in_degrees_;
};

} // namespace graphgenerator