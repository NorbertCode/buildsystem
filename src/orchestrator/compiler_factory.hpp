#pragma once
#include "compiler/abstract_compiler.hpp"
#include <cstdint>
#include <memory>

namespace orchestrator
{
/**
 * @brief Enum representing different implemented compilers.
 *
 * Used as a way for to select the compiler in the Orchestrator. A user can pass an enum value to the Python interface
 * and have their compiler set automatically.
 */
enum class CompilerType : std::uint8_t
{
    Gcc,  ///< Uses buildengine::GnuStyleCompiler with "g++" name.
    Clang ///< Uses buildengine::GnuStyleCompiler with "clang++" name.
};

class CompilerFactory
{
  public:
    /**
     * @brief Returns concrete instance of a compiler based on CompilerType.
     *
     * @param type The compiler class to build.
     * @param config Config passed to the compiler's constructor.
     */
    [[nodiscard]] static std::unique_ptr<buildengine::AbstractCompiler> create(CompilerType type,
                                                                               buildengine::CompilerConfig config);
};
} // namespace orchestrator