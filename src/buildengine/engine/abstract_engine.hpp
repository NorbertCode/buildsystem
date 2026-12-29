#pragma once
#include "build_target.hpp"
#include "compiler/abstract_compiler.hpp"
#include <filesystem>
#include <memory>
#include <span>
#include <utility>

namespace buildengine
{
/// @brief Configuration for the build engine.
struct EngineConfig
{
    std::filesystem::path build_path = "build"; ///< Path where the build artifacts will be placed.
};

/**
 * @brief Abstraction of the engine building the project.
 *
 * Handles building the project, given all targets. Uses the compiler to generate commands which are then run by the
 * engine. Implementations define how these commands are used. For example a `MakefileEngine` may generate Makefiles and
 * use Make to build the project, while a `DirectCompilationEngine` may perform the commands directly.
 */
class AbstractEngine
{
  public:
    /**
     * @param config Configuration for the build engine. Moved into the engine.
     * @param compiler Pointer to the compiler to use. Moved into the engine.
     */
    AbstractEngine(EngineConfig config, std::unique_ptr<AbstractCompiler> compiler)
        : config_(std::move(config)), compiler_(std::move(compiler))
    {
    }
    virtual ~AbstractEngine() = default;

    AbstractEngine(AbstractEngine const&) = delete;
    AbstractEngine& operator=(AbstractEngine const&) = delete;

    AbstractEngine(AbstractEngine&&) = default;
    AbstractEngine& operator=(AbstractEngine&&) = default;

    /**
     * @brief Builds the entire project.
     *
     * Performs building the given targets. What this means exactly is defined by concrete implementations.
     *
     * @param targets Collection of BuildTarget to build.
     */
    virtual void build(std::span<BuildTarget const> targets) = 0;

  protected:
    [[nodiscard]] EngineConfig const& getConfig() const
    {
        return config_;
    }

    [[nodiscard]] AbstractCompiler const& getCompiler()
    {
        return *compiler_;
    }

  private:
    EngineConfig config_;
    std::unique_ptr<AbstractCompiler> compiler_;
};
} // namespace buildengine