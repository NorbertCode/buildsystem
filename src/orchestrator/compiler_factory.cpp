#include "compiler_factory.hpp"
#include "compiler/abstract_compiler.hpp"
#include "compiler/gnu_style_compiler.hpp"
#include <memory>
#include <stdexcept>

namespace orchestrator
{
std::unique_ptr<buildengine::AbstractCompiler> CompilerFactory::create(CompilerType type,
                                                                       buildengine::CompilerConfig config)
{
    std::unique_ptr<buildengine::AbstractCompiler> compiler;

    switch (type)
    {
    case CompilerType::Gcc:
        compiler = std::make_unique<buildengine::GnuStyleCompiler>("g++", std::move(config));
        break;
    case CompilerType::Clang:
        compiler = std::make_unique<buildengine::GnuStyleCompiler>("clang++", std::move(config));
        break;
    default:
        throw std::runtime_error("Provided compiler type does not exist.");
        break;
    }

    return compiler;
}
} // namespace orchestrator