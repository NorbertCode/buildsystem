#pragma once
#include "target_type.hpp"
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace graphgenerator
{

using NodeId = std::size_t;

enum class SortAlgorithm : std::uint8_t;

struct TargetNode
{
    std::string name;
    common::TargetType type;
    std::vector<std::filesystem::path> sources;
    std::vector<std::filesystem::path> includes;
    std::vector<std::string> system_libraries;
    std::vector<std::string> compile_flags;
    std::vector<std::string> link_flags;
};

class DependencyGraph
{
  public:
    void addNode(std::string_view target_name);
    void addDependency(std::string_view prerequisite_name, std::string_view dependent_name);

    [[nodiscard]] int getNodeInDegree(NodeId target_index) const;
    [[nodiscard]] std::span<const NodeId> getNodeDependents(NodeId target_index) const;
    [[nodiscard]] size_t getNodeCount() const;

  private:
    std::vector<std::vector<NodeId>> dependents_;
    std::unordered_map<std::string_view, NodeId> name_to_index_;
    std::vector<int> in_degrees_;
};

} // namespace graphgenerator