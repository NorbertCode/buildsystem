#include "makefile_engine.hpp"
#include "build_target.hpp"
#include "compiler/abstract_compiler.hpp"
#include "engine/abstract_engine.hpp"
#include "file_manager.hpp"
#include "target_type.hpp"
#include <filesystem>
#include <iostream>
#include <ostream>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace buildengine
{
MakefileEngine::MakefileEngine(EngineConfig config, std::unique_ptr<AbstractCompiler> compiler,
                               std::ostream& output_stream)
    : AbstractEngine(std::move(config), std::move(compiler)), output_stream_(output_stream)
{
}

MakefileEngine::MakefileEngine(EngineConfig config, std::unique_ptr<AbstractCompiler> compiler)
    : AbstractEngine(std::move(config), std::move(compiler)),
      file_stream_(common::FileManager::openOutputFileStream("Makefile")), output_stream_(file_stream_)
{
}

void MakefileEngine::build(std::span<BuildTarget const> targets)
{
    executables_.clear();

    generateHeader();

    for (auto const& target : targets)
    {
        generateRules(target);

        if (target.getType() == common::TargetType::Executable)
        {
            executables_.push_back(executableFileFromTarget(target));
        }
    }

    generateCleanRule(executables_);
}

void MakefileEngine::setOutput(std::ostream& output_stream)
{
    output_stream_ = output_stream;
}

void MakefileEngine::generateHeader()
{
    output_stream_.get() << ".DEFAULT_GOAL := all\n";
    output_stream_.get() << ".PHONY: all clean\n\n";
}

void MakefileEngine::generateRules(BuildTarget const& target)
{
    for (auto const& source_file : target.getSources())
    {
        std::filesystem::path const object_file = objectFileFromSource(source_file);
        auto const command = joinStrings(getCompiler().generateCompileCommand(source_file, object_file, target), " ");
        auto const headers = target.getFileHeadersRecursively(source_file, target.getIncludes());

        output_stream_.get() << object_file.string() << ": " << source_file.string();

        for (auto const& header : headers)
        {
            output_stream_.get() << " " << header.string();
        }

        output_stream_.get() << "\n\t" << command << "\n\n";
    }

    if (target.getType() == common::TargetType::Executable)
    {
        std::vector<std::filesystem::path> object_files;

        for (auto const& source_file : target.getSourcesRecursively())
        {
            object_files.push_back(objectFileFromSource(source_file));
        }

        const auto target_path = executableFileFromTarget(target);

        output_stream_.get() << "all: " << target_path.string() << "\n";
        output_stream_.get() << target_path.string() << ":";

        for (auto const& object_file : object_files)
        {
            output_stream_.get() << " " << object_file.string();
        }

        auto command = joinStrings(getCompiler().generateLinkCommand(object_files, target_path, target), " ");

        output_stream_.get() << "\n\t" << command << "\n\n";
    }
}

std::string MakefileEngine::joinStrings(std::span<std::string const> strings, std::string_view separator)
{
    size_t string_size = separator.size() * (strings.size() - 1);
    for (const auto& str : strings)
    {
        string_size += str.size();
    }

    std::string output;
    output.reserve(string_size);

    output += strings[0];
    for (size_t i = 1; i < strings.size(); ++i)
    {
        output += separator;
        output += strings[i];
    }

    return output;
}

std::filesystem::path MakefileEngine::objectFileFromSource(const std::filesystem::path& source_file) const
{
    std::filesystem::path object_file = getConfig().build_path / source_file.filename();
    object_file.replace_extension(".o");

    return object_file;
}

std::filesystem::path MakefileEngine::executableFileFromTarget(BuildTarget const& target) const
{
    return getConfig().build_path / target.getName();
}

void MakefileEngine::generateCleanRule(std::span<std::filesystem::path const> additional_files)
{
    output_stream_.get() << "clean:\n\trm -rf " << getConfig().build_path.string() << "/*.o";

    for (auto const& file : additional_files)
    {
        output_stream_.get() << " " << file.string();
    }

    output_stream_.get() << "\n\n";
}
} // namespace buildengine