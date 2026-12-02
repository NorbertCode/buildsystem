#pragma once
#include <filesystem>
#include <string>
#include <vector>

namespace buildengine
{
enum class BuildTargetType
{
    Executable,
    Library
};

struct BuildTarget
{
    std::string name;
    BuildTargetType type;

    std::vector<std::filesystem::path> sources;
    std::vector<std::filesystem::path> includes;

    std::vector<std::string> dependencies;
    std::vector<std::string> system_libs;

    std::vector<std::string> compile_flags;
    std::vector<std::string> link_flags;
};
} // namespace buildengine