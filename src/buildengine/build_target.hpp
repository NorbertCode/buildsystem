#pragma once
#include "target_type.hpp"
#include <filesystem>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace buildengine
{

/**
 * @brief Target of the Build System - any library, executable, etc.
 *
 * Represents any target. Contains its source files, includes, dependencies, libraries and flags.
 */
class BuildTarget
{
  public:
    /**
     * @brief BuildTarget Constructor.
     *
     * @param name Unique target name
     * @param type Target type (executable or library)
     * @param sources Paths to the target's source files
     * @param includes Paths to the target's includes
     * @param system_libraries System library names (for example: "pthread", without "-l")
     * @param compile_flags Compilation flags (for example: "-Wall")
     * @param link_flags Linking flags
     */
    BuildTarget(std::string name, common::TargetType type, std::vector<std::filesystem::path> sources,
                std::vector<std::filesystem::path> includes, std::vector<std::string> system_libraries,
                std::vector<std::string> compile_flags, std::vector<std::string> link_flags);

    /// @name Getters
    /// @{
    [[nodiscard]] std::string_view getName() const;
    [[nodiscard]] common::TargetType getType() const;

    [[nodiscard]] std::span<std::filesystem::path const> getSources() const;
    [[nodiscard]] std::span<std::filesystem::path const> getIncludes() const;

    [[nodiscard]] std::span<std::reference_wrapper<BuildTarget const> const> getDependencies() const;

    /**
     * @return References to system library names in a format like "pthread". The names do **not** include "-l".
     */
    [[nodiscard]] std::span<std::string const> getSystemLibraries() const;

    [[nodiscard]] std::span<std::string const> getCompileFlags() const;
    [[nodiscard]] std::span<std::string const> getLinkFlags() const;

    /**
     * @brief Collects source files of this build target and all its dependencies recursively without duplicates.
     * @return References to source file paths.
     * @warning This assumes no cyclic dependencies are present - you must check this yourself beforehand.
     */
    [[nodiscard]] std::vector<std::reference_wrapper<std::filesystem::path const>> getSourcesRecursively() const;

    /**
     * @brief Collects locally defined header files (not system ones) and their prerequisites recursively without
     * duplicates of given source file listed in sources_.
     *
     * @param source_file .cpp file which headers we want to get
     * @param include_dir Included subdirectories of the source file.
     *
     * @return Vector of header file paths.
     */
    [[nodiscard]] std::vector<std::filesystem::path> getFileHeadersRecursively(
        std::filesystem::path const& source_file, std::vector<std::filesystem::path> const& include_dir) const;

    /**
     * @brief Collects system libraries of this build target and all its dependencies recursively without duplicates.
     * @return References to system library names in a format like "pthread". The names do **not** include "-l".
     * @warning This assumes no cyclic dependencies are present - you must check this yourself beforehand.
     */
    [[nodiscard]] std::vector<std::string_view> getSystemLibrariesRecursively() const;
    /// @}

    /**
     * @brief Adds a dependency to this build target.
     * @warning This stores a reference, which may lead to dangling references. Please ensure the address of the
     * BuildTarget won't change. In practice, this means that if you are storing BuildTargets in a vector, you cannot
     * modify the vector after using addDependencies(), as this may cause address changes.
     */
    void addDependency(BuildTarget const& dependency);

  private:
    std::string name_;
    common::TargetType type_;

    std::vector<std::filesystem::path> sources_;
    std::vector<std::filesystem::path> includes_;

    std::vector<std::reference_wrapper<BuildTarget const>> dependencies_;
    std::vector<std::string> system_libraries_;

    std::vector<std::string> compile_flags_;
    std::vector<std::string> link_flags_;

    // Allow for cross-platform use because of how different OSes handle paths
    using PathView = std::basic_string_view<std::filesystem::path::value_type>;

    [[nodiscard]] static std::optional<std::filesystem::path> resolveInclude(
        std::filesystem::path const& raw_include, std::filesystem::path const& including_file,
        std::vector<std::filesystem::path> const& include_dir);

    // The below methods have `out` as an argument to prevent allocations
    // They also use pointers instead of reference_wrapper, because reference_wrapper isn't hashable

    void collectSources(std::vector<std::reference_wrapper<std::filesystem::path const>>& out,
                        std::unordered_set<PathView>& seen, // Can't be a ptr, because it would compare addresses
                        std::unordered_set<BuildTarget const*>& visited) const;

    void collectHeaders(std::vector<std::filesystem::path>& out, std::filesystem::path const& current_file,
                        std::vector<std::filesystem::path> const& include_dir,
                        std::unordered_set<std::string>& visited) const;

    void collectSystemLibraries(std::vector<std::string_view>& out, std::unordered_set<std::string_view>& seen,
                                std::unordered_set<BuildTarget const*>& visited) const;
};
} // namespace buildengine