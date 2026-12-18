#include "compiler_factory.hpp"
#include "compiler/abstract_compiler.hpp"
#include "compiler/gcc_compiler.hpp"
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
    case orchestrator::CompilerType::Gcc:
        compiler = std::make_unique<buildengine::GccCompiler>(std::move(config));
        break;
    default:
        throw std::runtime_error("Provided compiler type does not exist.");
        break;
    }

    return compiler;
}
} // namespace orchestrator