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

std::vector<std::string> GccCompiler::generateCompileCommand(std::filesystem::path const& source_file,
                                                             std::filesystem::path const& object_file,
                                                             BuildTarget const& target) const
{
    std::vector<std::string> arguments{};

    arguments.emplace_back(getName());
    arguments.push_back(std::format("-std={}", getConfig().cpp_standard));

    for (auto const& flag : target.getCompileFlags())
    {
        arguments.push_back(flag);
    }

    for (auto const& include : target.getIncludes())
    {
        arguments.push_back(std::format("-I{}", include.string()));
    }

    arguments.emplace_back("-c");
    arguments.push_back(source_file.string());

    arguments.emplace_back("-o");
    arguments.push_back(object_file.string());

    return arguments;
}

std::vector<std::string> GccCompiler::generateLinkCommand(std::span<std::filesystem::path const> object_files,
                                                          std::filesystem::path const& output_file,
                                                          BuildTarget const& target) const
{
    std::vector<std::string> arguments{};

    arguments.emplace_back(getName());

    for (auto const& flag : target.getLinkFlags())
    {
        arguments.push_back(flag);
    }

    for (auto const& object_file : object_files)
    {
        arguments.push_back(object_file.string());
    }

    arguments.emplace_back("-o");
    arguments.push_back(output_file.string());

    for (auto const system_library : target.getSystemLibrariesRecursively())
    {
        arguments.push_back(std::format("-l{}", system_library));
    }

    return arguments;
}
} // namespace buildengine