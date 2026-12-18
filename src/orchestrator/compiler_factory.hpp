#pragma once
#include "compiler/abstract_compiler.hpp"
#include <cstdint>
#include <memory>

namespace orchestrator
{
enum class CompilerType : std::uint8_t
{
    Gcc
};

class CompilerFactory
{
  public:
    [[nodiscard]] static std::unique_ptr<buildengine::AbstractCompiler> create(CompilerType type,
                                                                               buildengine::CompilerConfig config);
};
} // namespace orchestrator