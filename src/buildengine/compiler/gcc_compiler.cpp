#include "gcc_compiler.hpp"
#include "build_target.hpp"
#include <filesystem>
#include <format>
#include <string>
#include <string_view>
#include <vector>

namespace buildengine
{
GccCompiler::GccCompiler(CompilerConfig config) : AbstractCompiler(std::move(config)) {}

std::string_view GccCompiler::getName() const
{
    return name_;
}

std::vector<std::string> GccCompiler::generateCompileCommand(const std::filesystem::path& source_file,
                                                             const std::filesystem::path& object_file,
                                                             const BuildTarget& target) const
{
    std::vector<std::string> arguments{};

    arguments.emplace_back(getName());
    arguments.push_back(std::format("-std={}", getConfig().cpp_standard));

    for (const auto& flag : target.getCompileFlags())
    {
        arguments.push_back(flag);
    }

    for (const auto& include : target.getIncludes())
    {
        arguments.push_back(std::format("-I{}", include.string()));
    }

    arguments.emplace_back("-c");
    arguments.push_back(source_file.string());

    arguments.emplace_back("-o");
    arguments.push_back(object_file.string());

    return arguments;
}

std::vector<std::string> GccCompiler::generateLinkCommand(std::span<const std::filesystem::path> object_files,
                                                          const std::filesystem::path& output_file,
                                                          const BuildTarget& target) const
{
    std::vector<std::string> arguments{};

    arguments.emplace_back(getName());

    for (const auto& flag : target.getLinkFlags())
    {
        arguments.push_back(flag);
    }

    for (const auto& object_file : object_files)
    {
        arguments.push_back(object_file.string());
    }

    arguments.emplace_back("-o");
    arguments.push_back(output_file.string());

    for (const auto system_library : target.getSystemLibrariesRecursively())
    {
        arguments.push_back(std::format("-l{}", system_library));
    }

    return arguments;
}
} // namespace buildengine