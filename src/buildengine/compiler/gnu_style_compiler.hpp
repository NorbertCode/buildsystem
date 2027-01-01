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
 * @brief AbstractCompiler implementation for GNU-style compilers (gcc, clang)
 */
class GnuStyleCompiler : public AbstractCompiler
{
  public:
    /**
     * @param name Name of the compiler. Will be used as the name of the command to call (g++, clang++). Moved into the
     * compiler.
     * @param config Configuration options for the compiler. Moved into the compiler.
     */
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