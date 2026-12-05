#include <cstdint>
namespace buildengine
{
enum class BuildTargetType : std::uint8_t
{
    Executable,
    Library
};
} // namespace buildengine
