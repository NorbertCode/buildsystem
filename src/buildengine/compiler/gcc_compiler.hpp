#pragma once
#include "abstract_compiler.hpp"
#include "build_target.hpp"
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace buildengine
{
/**
 * @brief AbstractCompiler implementation using the `g++` compiler.
 */
class GccCompiler : public AbstractCompiler
{
  public:
    GccCompiler(CompilerConfig config);

    [[nodiscard]] std::string_view getName() const override;

    [[nodiscard]] std::vector<std::string> generateCompileCommand(const std::filesystem::path& source_file,
                                                                  const std::filesystem::path& object_file,
                                                                  const BuildTarget& target) const override;

    [[nodiscard]] std::vector<std::string> generateLinkCommand(std::span<const std::filesystem::path> object_files,
                                                               const std::filesystem::path& output_file,
                                                               const BuildTarget& target) const override;

  private:
    static constexpr std::string_view name_ = "g++";
};
} // namespace buildengine