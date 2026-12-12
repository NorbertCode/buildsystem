#pragma once
#include "abstract_engine.hpp"
#include "build_target.hpp"
#include "compiler/abstract_compiler.hpp"
#include <filesystem>
#include <functional>
#include <memory>
#include <ostream>
#include <span>
#include <string>
#include <string_view>

namespace buildengine
{
class MakefileEngine : public AbstractEngine
{
  public:
    MakefileEngine(EngineConfig config, std::unique_ptr<AbstractCompiler> compiler, std::ostream& output_stream);

    void build(std::span<const BuildTarget> targets) override;

  private:
    std::reference_wrapper<std::ostream> output_stream_;

    void generateHeader();
    void generateRules(const BuildTarget& target);

    [[nodiscard]] std::filesystem::path objectFileFromSource(const std::filesystem::path& source_file) const;

    static std::string joinStrings(std::span<const std::string> strings, std::string_view separator);
};
} // namespace buildengine