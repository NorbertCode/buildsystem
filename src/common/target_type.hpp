#pragma once
#include <cstdint>
namespace common
{
/// @brief Enum class representing different build targets.
enum class TargetType : std::uint8_t
{
    Executable,
    Library
};
} // namespace common
