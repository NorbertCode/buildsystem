#pragma once
#include "build_target.hpp"
#include "compiler/abstract_compiler.hpp"
#include <functional>
#include <memory>
#include <utility>
#include <vector>

namespace buildengine
{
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
    AbstractEngine(std::unique_ptr<AbstractCompiler> compiler) : compiler_(std::move(compiler)) {}
    virtual ~AbstractEngine() = default;

    AbstractEngine(const AbstractEngine&) = delete;
    AbstractEngine& operator=(const AbstractEngine&) = delete;

    AbstractEngine(AbstractEngine&&) = default;
    AbstractEngine& operator=(AbstractEngine&&) = default;

    /**
     * @warning Stores a reference to target. Make sure the target's lifetime is longer than the engine's.
     */
    void addTarget(const BuildTarget& target)
    {
        targets_.emplace_back(target);
    }

    /**
     * @brief Builds the entire project.
     *
     * Performs building the entire project. All targets must be given beforehand via addTarget().
     */
    virtual void build() = 0;

  protected:
    std::unique_ptr<AbstractCompiler> getCompiler();

  private:
    std::vector<std::reference_wrapper<const BuildTarget>> targets_;
    std::unique_ptr<AbstractCompiler> compiler_;
};
} // namespace buildengine