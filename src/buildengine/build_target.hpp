#pragma once
#include <cstdint>
#include <filesystem>
#include <functional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace buildengine
{
enum class BuildTargetType : std::uint8_t
{
    Executable,
    Library
};

class BuildTarget
{
  public:
    BuildTarget(std::string name, BuildTargetType type, std::vector<std::filesystem::path> sources,
                std::vector<std::filesystem::path> includes, std::vector<std::string> system_libraries,
                std::vector<std::string> compile_flags, std::vector<std::string> link_flags);

    [[nodiscard]] std::string_view getName() const;
    [[nodiscard]] BuildTargetType getType() const;

    [[nodiscard]] std::span<const std::filesystem::path> getSources() const;
    [[nodiscard]] std::span<const std::filesystem::path> getIncludes() const;

    [[nodiscard]] std::span<const std::reference_wrapper<const BuildTarget>> getDependencies() const;
    [[nodiscard]] std::span<const std::string> getSystemLibraries() const;

    [[nodiscard]] std::span<const std::string> getCompileFlags() const;
    [[nodiscard]] std::span<const std::string> getLinkFlags() const;

    [[nodiscard]] std::vector<std::reference_wrapper<const std::filesystem::path>> getSourcesRecursively() const;
    [[nodiscard]] std::vector<std::string_view> getSystemLibrariesRecursively() const;

    void addDependency(const BuildTarget& dependency);

  private:
    std::string name_;
    BuildTargetType type_;

    std::vector<std::filesystem::path> sources_;
    std::vector<std::filesystem::path> includes_;

    std::vector<std::reference_wrapper<const BuildTarget>> dependencies_;
    std::vector<std::string> system_libraries_;

    std::vector<std::string> compile_flags_;
    std::vector<std::string> link_flags_;

    // Allow for cross-platform use because of how different OSes handle paths
    using PathView = std::basic_string_view<std::filesystem::path::value_type>;

    // The below methods have `out` as an argument to prevent allocations
    // They also use pointers instead of reference_wrapper, because reference_wrapper isn't hashable

    void collectSources(std::vector<std::reference_wrapper<const std::filesystem::path>>& out,
                        std::unordered_set<PathView>& seen, // Can't be a ptr, because it would compare addresses
                        std::unordered_set<const BuildTarget*>& visited) const;

    void collectSystemLibraries(std::vector<std::string_view>& out, std::unordered_set<std::string_view>& seen,
                                std::unordered_set<const BuildTarget*>& visited) const;
};
} // namespace buildengine