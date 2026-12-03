#include "build_target.hpp"
#include <filesystem>
#include <functional>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace buildengine
{
std::string_view BuildTarget::getName() const
{
    return name_;
}

BuildTargetType BuildTarget::getType() const
{
    return type_;
}

std::span<const std::filesystem::path> BuildTarget::getSources() const
{
    return sources_;
}

std::span<const std::filesystem::path> BuildTarget::getIncludes() const
{
    return includes_;
}

std::span<const std::reference_wrapper<const BuildTarget>> BuildTarget::getDependencies() const
{
    return dependencies_;
}

std::span<const std::string> BuildTarget::getSystemLibraries() const
{
    return system_libraries_;
}

std::span<const std::string> BuildTarget::getCompileFlags() const
{
    return compile_flags_;
}

std::span<const std::string> BuildTarget::getLinkFlags() const
{
    return link_flags_;
}

std::vector<std::reference_wrapper<const std::filesystem::path>> BuildTarget::getSourcesRecursively() const
{
    std::vector<std::reference_wrapper<const std::filesystem::path>> all_sources{};
    std::unordered_set<PathView> seen{};
    std::unordered_set<const BuildTarget*> visited{};

    collectSources(all_sources, seen, visited);

    return all_sources;
}

std::vector<std::string_view> BuildTarget::getSystemLibrariesRecursively() const
{
    std::vector<std::string_view> all_libraries{};
    std::unordered_set<std::string_view> seen{};
    std::unordered_set<const BuildTarget*> visited{};

    collectSystemLibraries(all_libraries, seen, visited);

    return all_libraries;
}

void BuildTarget::collectSources(std::vector<std::reference_wrapper<const std::filesystem::path>>& out,
                                 std::unordered_set<PathView>& seen,
                                 std::unordered_set<const BuildTarget*>& visited) const
{
    if (!visited.insert(this).second)
    {
        return;
    }

    for (const auto& source : sources_)
    {
        if (seen.insert(source.native()).second)
        {
            out.emplace_back(source);
        }
    }

    for (const auto& dependency : dependencies_)
    {
        dependency.get().collectSources(out, seen, visited);
    }
}

void BuildTarget::collectSystemLibraries(std::vector<std::string_view>& out, std::unordered_set<std::string_view>& seen,
                                         std::unordered_set<const BuildTarget*>& visited) const
{
    if (!visited.insert(this).second)
    {
        return;
    }

    for (const auto& system_library : system_libraries_)
    {
        if (seen.insert(system_library).second)
        {
            out.push_back(system_library);
        }
    }

    for (const auto& dependency : dependencies_)
    {
        dependency.get().collectSystemLibraries(out, seen, visited);
    }
}
} // namespace buildengine