#pragma once
#include "build_target.hpp"
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace buildengine
{
/// @brief Configuration options passed to compilers' constructors.
struct CompilerConfig
{
    std::string cpp_standard = "c++11"; ///< C++ standard version, for example "c++11".
};

/**
 * @brief Abstraction of a compiler.
 *
 * Provides a polymorphic interface for usage of different compilers.
 */
class AbstractCompiler
{
  public:
    /// @param config Configuration options for the compiler. Moved into the compiler.
    AbstractCompiler(CompilerConfig config) : config_(std::move(config)) {}

    virtual ~AbstractCompiler() = default;

    AbstractCompiler(AbstractCompiler const&) = default;
    AbstractCompiler& operator=(AbstractCompiler const&) = default;

    AbstractCompiler(AbstractCompiler&&) = default;
    AbstractCompiler& operator=(AbstractCompiler&&) = default;

    /**
     * @brief Virtual name of the compiler. Derived classes override this to set their own names.
     */
    [[nodiscard]] virtual std::string_view getName() const = 0;

    /**
     * @brief Generates a compiler command for the given source file of the given target.
     *
     * Generates compilation commands like `g++ -c main.cpp -o main.o`. Must be linked in a separate step using
     * generateLinkCommand().
     *
     * @param source_file The source file to compile. This should (but does not have to) be one of the source files from
     *                    the target. Using a different file is most often not intended, but will result in it being
     *                    compiled with all the options, includes, etc. of the target.
     * @param object_file Path of the output `.o` file.
     * @param target The target, from which all information about the source file should be taken from: includes,
     *               dependencies, flags, etc.
     * @return Vector of arguments for the compiler commmand, with the first one being the name of the compiler.
     */
    [[nodiscard]] virtual std::vector<std::string> generateCompileCommand(std::filesystem::path const& source_file,
                                                                          std::filesystem::path const& object_file,
                                                                          BuildTarget const& target) const = 0;

    /**
     * @brief Generates a linker command for the given target.
     *
     * Generates linking commands like `g++ main.o lib.o -o main`. Must be compiled beforehand using
     * generateCompileCommand().
     *
     * @param object_files Paths of files, which will be linked into output_file.
     * @param output_file Path of the output linked file.
     * @param target The target to be linked.
     * @return Vector of arguments for the compiler link commmand, with the first one being the name of the compiler.
     */
    [[nodiscard]] virtual std::vector<std::string> generateLinkCommand(
        std::span<std::filesystem::path const> object_files, std::filesystem::path const& output_file,
        BuildTarget const& target) const = 0;

  protected:
    [[nodiscard]] CompilerConfig const& getConfig() const
    {
        return config_;
    };

  private:
    CompilerConfig config_;
};
} // namespace buildengine