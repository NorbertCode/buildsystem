#include "build_target.hpp"
#include "file_manager.hpp"
#include "lexer/lexer.hpp"
#include <filesystem>
#include <functional>
#include <optional>
#include <string_view>
#include <system_error>
#include <unordered_set>
#include <utility>
#include <vector>

namespace buildengine
{
BuildTarget::BuildTarget(std::string name, common::TargetType type, std::vector<std::filesystem::path> sources,
                         std::vector<std::filesystem::path> includes, std::vector<std::string> system_libraries,
                         std::vector<std::string> compile_flags, std::vector<std::string> link_flags)
    : name_(std::move(name)), type_(type), sources_(std::move(sources)), includes_(std::move(includes)),
      system_libraries_(std::move(system_libraries)), compile_flags_(std::move(compile_flags)),
      link_flags_(std::move(link_flags))
{
}

std::string_view BuildTarget::getName() const
{
    return name_;
}

common::TargetType BuildTarget::getType() const
{
    return type_;
}

std::span<std::filesystem::path const> BuildTarget::getSources() const
{
    return sources_;
}

std::span<std::filesystem::path const> BuildTarget::getIncludes() const
{
    return includes_;
}

std::span<std::reference_wrapper<BuildTarget const> const> BuildTarget::getDependencies() const
{
    return dependencies_;
}

std::span<std::string const> BuildTarget::getSystemLibraries() const
{
    return system_libraries_;
}

std::span<std::string const> BuildTarget::getCompileFlags() const
{
    return compile_flags_;
}

std::span<std::string const> BuildTarget::getLinkFlags() const
{
    return link_flags_;
}

std::vector<std::reference_wrapper<std::filesystem::path const>> BuildTarget::getSourcesRecursively() const
{
    std::vector<std::reference_wrapper<std::filesystem::path const>> all_sources{};
    std::unordered_set<PathView> seen{};
    std::unordered_set<BuildTarget const*> visited{};

    collectSources(all_sources, seen, visited);

    return all_sources;
}

std::vector<std::filesystem::path> BuildTarget::getFileHeadersRecursively(
    std::filesystem::path const& source_file, std::span<std::filesystem::path const> include_dir) const
{
    std::vector<std::filesystem::path> headers;
    std::unordered_set<std::string> visited;

    visited.insert(std::filesystem::weakly_canonical(source_file).string());
    collectHeaders(headers, source_file, include_dir, visited);
    return headers;
}

std::vector<std::string_view> BuildTarget::getSystemLibrariesRecursively() const
{
    std::vector<std::string_view> all_libraries{};
    std::unordered_set<std::string_view> seen{};
    std::unordered_set<BuildTarget const*> visited{};

    collectSystemLibraries(all_libraries, seen, visited);

    return all_libraries;
}

void BuildTarget::addDependency(BuildTarget const& dependency)
{
    dependencies_.emplace_back(dependency);
}

std::optional<std::filesystem::path> BuildTarget::resolveInclude(std::filesystem::path const& raw_include,
                                                                 std::filesystem::path const& including_file,
                                                                 std::span<std::filesystem::path const> include_dir)
{
    std::error_code erc;

    auto local_file = including_file.parent_path() / raw_include;
    if (std::filesystem::is_regular_file(local_file, erc))
    {
        return local_file;
    }

    for (auto const& directory : include_dir)
    {
        auto candidate_file = directory / raw_include;
        if (std::filesystem::is_regular_file(candidate_file, erc))
        {
            return candidate_file;
        }
    }
    return std::nullopt;
}

void BuildTarget::collectSources(std::vector<std::reference_wrapper<std::filesystem::path const>>& out,
                                 std::unordered_set<PathView>& seen,
                                 std::unordered_set<BuildTarget const*>& visited) const
{
    if (!visited.insert(this).second)
    {
        return;
    }

    for (auto const& source : sources_)
    {
        if (seen.insert(source.native()).second)
        {
            out.emplace_back(source);
        }
    }

    for (auto const& dependency : dependencies_)
    {
        dependency.get().collectSources(out, seen, visited);
    }
}

void BuildTarget::collectHeaders(std::vector<std::filesystem::path>& out, std::filesystem::path const& current_file,
                                 std::span<std::filesystem::path const> include_dir,
                                 std::unordered_set<std::string>& visited) const
{
    for (auto const& raw_include : scanIncludes(common::FileManager::readFile(current_file)))
    {
        auto found = resolveInclude(raw_include, current_file, include_dir);
        if (!found)
        {
            continue;
        }

        std::string key = std::filesystem::weakly_canonical(*found).string();
        if (!visited.insert(std::move(key)).second)
        {
            continue;
        }

        out.push_back(found->lexically_normal());
        collectHeaders(out, *found, include_dir, visited);
    }
}

void BuildTarget::collectSystemLibraries(std::vector<std::string_view>& out, std::unordered_set<std::string_view>& seen,
                                         std::unordered_set<BuildTarget const*>& visited) const
{
    if (!visited.insert(this).second)
    {
        return;
    }

    for (auto const& system_library : system_libraries_)
    {
        if (seen.insert(system_library).second)
        {
            out.push_back(system_library);
        }
    }

    for (auto const& dependency : dependencies_)
    {
        dependency.get().collectSystemLibraries(out, seen, visited);
    }
}
} // namespace buildengine