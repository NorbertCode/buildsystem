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
class GnuStyleCompiler : public AbstractCompiler
{
  public:
    GnuStyleCompiler(std::string name, CompilerConfig config);

    [[nodiscard]] std::string_view getName() const override;

    [[nodiscard]] std::vector<std::string> generateCompileCommand(std::filesystem::path const& source_file,
                                                                  std::filesystem::path const& object_file,
                                                                  BuildTarget const& target) const override;

    [[nodiscard]] std::vector<std::string> generateLinkCommand(std::span<std::filesystem::path const> object_files,
                                                               std::filesystem::path const& output_file,
                                                               BuildTarget const& target) const override;

  private:
    std::string name_;
};
} // namespace buildengine