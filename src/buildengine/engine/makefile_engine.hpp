#pragma once
#include "abstract_engine.hpp"
#include "build_target.hpp"
#include <filesystem>
#include <fstream>
#include <functional>
#include <ostream>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace buildengine
{
/**
 * @brief Implementation of AbstractEngine, which builds the program using a Makefile.
 *
 * Generates a Makefile based on given targets. The Makefile is written to a stream.
 */
class MakefileEngine : public AbstractEngine
{
  public:
    /**
     * @brief Custom output constructor.
     * @param config Configuration for the build engine. Moved into the engine.
     * @param compiler Pointer to the compiler to use. Moved into the engine.
     * @param output_stream Reference to the output stream where the generated Makefile will be written to.
     */
    MakefileEngine(EngineConfig config, std::unique_ptr<AbstractCompiler> compiler, std::ostream& output_stream);

    /**
     * @brief Default output constructor.
     *
     * Output will be set to an std::ofstream poiting to `<build_path>/Makefile`.
     *
     * @param config Configuration for the build engine. Moved into the engine.
     * @param compiler Pointer to the compiler to use. Moved into the engine.
     */
    MakefileEngine(EngineConfig config, std::unique_ptr<AbstractCompiler> compiler);

    /**
     * @brief Builds the entire project.
     *
     * Writes the generated Makefile to the output stream. The generated Makefile provides phonies for `all` and
     * `clean`, as well as rules for compiling all source files and linking all executables.
     *
     * Each source file of each target is compiled using commands like `gcc -c`. Only executables link all their object
     * files (including object files of recursive dependencies).
     *
     * The `clean` rule removes all object files and executable files from the build directory.
     *
     * @param targets Collection of BuildTarget to build.
     */
    void build(std::span<BuildTarget const> targets) override;

    /**
     * @brief Sets the output stream.
     * @param output_stream The stream where the Makefile will be written to.
     */
    void setOutput(std::ostream& output_stream);

  private:
    std::ofstream file_stream_; // On default stream this class has to own the file stream to prevent lifetime issues
    std::reference_wrapper<std::ostream> output_stream_;

    std::vector<std::filesystem::path> executables_; // Keeps track of executables to add to make clean

    void generateHeader();
    void generateRules(const BuildTarget& target);
    void generateCleanRule(std::span<std::filesystem::path const> additional_files);

    [[nodiscard]] std::filesystem::path relativePathFromSource(std::filesystem::path const& source_file) const;
    [[nodiscard]] static std::filesystem::path objectFileFromSource(std::filesystem::path const& source_file);
    [[nodiscard]] static std::filesystem::path executableFileFromTarget(BuildTarget const& target);

    static std::string joinStrings(std::span<std::string const> strings, std::string_view separator);
};
} // namespace buildengine