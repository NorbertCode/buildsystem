#include "build_target.hpp"
#include <filesystem>
#include <functional>
#include <string_view>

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
} // namespace buildengine