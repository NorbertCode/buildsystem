#pragma once
#include "build_target.hpp"
#include "compiler/abstract_compiler.hpp"
#include <filesystem>
#include <memory>
#include <span>
#include <utility>

namespace buildengine
{
struct EngineConfig
{
    std::filesystem::path build_path;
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
    AbstractEngine(EngineConfig config, std::unique_ptr<AbstractCompiler> compiler)
        : config_(std::move(config)), compiler_(std::move(compiler))
    {
    }
    virtual ~AbstractEngine() = default;

    AbstractEngine(const AbstractEngine&) = delete;
    AbstractEngine& operator=(const AbstractEngine&) = delete;

    AbstractEngine(AbstractEngine&&) = default;
    AbstractEngine& operator=(AbstractEngine&&) = default;

    /**
     * @brief Builds the entire project.
     *
     * Performs building the entire project. All targets must be given beforehand via addTarget().
     *
     * @param targets Collection of BuildTarget to build.
     */
    virtual void build(std::span<const BuildTarget> targets) = 0;

  protected:
    [[nodiscard]] const EngineConfig& getConfig() const
    {
        return config_;
    }

    [[nodiscard]] const AbstractCompiler& getCompiler()
    {
        return *compiler_;
    }

  private:
    EngineConfig config_;
    std::unique_ptr<AbstractCompiler> compiler_;
};
} // namespace buildengine