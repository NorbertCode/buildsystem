#pragma once
#include "compiler/abstract_compiler.hpp"
#include "engine/abstract_engine.hpp"
#include <cstdint>
#include <memory>

namespace orchestrator
{
/**
 * @brief Enum representing different implemented build engines.
 *
 * Used as a way for to select the engine in the Orchestrator. A user can pass an enum value to the Python interface
 * and have their engine set automatically.
 */
enum class EngineType : std::uint8_t
{
    MakefileEngine ///< Uses buildengine::MakefileEngine.
};

class EngineFactory
{
  public:
    /**
     * @brief Returns concrete instance of a build engine based on EngineType.
     *
     * @param type The engine class to build.
     * @param config Config passed to the engine's constructor.
     * @param compiler Pointer to buildengine::AbstractCompiler passed to the engine's constructor
     */
    [[nodiscard]] static std::unique_ptr<buildengine::AbstractEngine> create(
        EngineType type, buildengine::EngineConfig config, std::unique_ptr<buildengine::AbstractCompiler> compiler);
};
} // namespace orchestrator