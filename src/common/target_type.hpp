#pragma once
#include <cstdint>
namespace common
{
enum class TargetType : std::uint8_t
{
    Executable,
    Library
};
} // namespace common
