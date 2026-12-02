#pragma once
#include "build_target.hpp"
#include <filesystem>
#include <string>
#include <string_view>
#include <utility>

namespace buildengine
{
struct CompilerConfig
{
    std::string cpp_standard;
};

class AbstractCompiler
{
  public:
    AbstractCompiler(CompilerConfig config) : config_(std::move(config)) {}
    virtual ~AbstractCompiler() = default;

    AbstractCompiler(const AbstractCompiler&) = default;
    AbstractCompiler& operator=(const AbstractCompiler&) = default;

    AbstractCompiler(AbstractCompiler&&) = default;
    AbstractCompiler& operator=(AbstractCompiler&&) = default;

    [[nodiscard]]
    virtual std::string_view getName() const = 0;

    [[nodiscard]]
    virtual std::string generateCompileCommand(const std::filesystem::path& source_file,
                                               const BuildTarget& target) const = 0;

    [[nodiscard]]
    virtual std::string generateLinkCommand(const BuildTarget& target) const = 0;

  protected:
    [[nodiscard]]
    const CompilerConfig& getConfig() const;

  private:
    CompilerConfig config_;
};
} // namespace buildengine