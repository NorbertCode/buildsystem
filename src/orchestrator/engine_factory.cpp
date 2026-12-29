#include "engine_factory.hpp"
#include "compiler/abstract_compiler.hpp"
#include "engine/abstract_engine.hpp"
#include "engine/makefile_engine.hpp"
#include <memory>

namespace orchestrator
{
std::unique_ptr<buildengine::AbstractEngine> create(EngineType type, buildengine::EngineConfig config,
                                                    std::unique_ptr<buildengine::AbstractCompiler> compiler)
{
    std::unique_ptr<buildengine::AbstractEngine> engine;

    switch (type)
    {
    case EngineType::MakefileEngine:
        engine = std::make_unique<buildengine::MakefileEngine>(std::move(config), std::move(compiler));
        break;
    default:
        throw std::runtime_error("Provided engine type does not exist.");
        break;
    }

    return engine;
}
} // namespace orchestrator