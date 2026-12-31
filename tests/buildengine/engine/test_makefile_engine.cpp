#include "build_target.hpp"
#include "compiler/abstract_compiler.hpp"
#include "compiler/gcc_compiler.hpp"
#include "engine/abstract_engine.hpp"
#include "engine/makefile_engine.hpp"
#include "file_manager.hpp"
#include "target_type.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace buildengine;

std::string normalizeSlashes(std::string str)
{
    std::replace(str.begin(), str.end(), '\\', '/');
    return str;
}

std::string normalizeNewlines(std::string str)
{
    std::erase(str, '\r');
    return str;
}

// MakefileEngine uses fs::relative() which requires the files and directories to actually exist
void setupFiles(std::span<BuildTarget const> targets, fs::path const& build_path)
{
    fs::create_directories(build_path);

    for (auto const& target : targets)
    {
        for (auto const& source_file : target.getSources())
        {
            if (source_file.has_parent_path())
            {
                fs::create_directories(source_file.parent_path());
            }

            std::ofstream(source_file.string()); // NOLINT: Create source file
        }
    }
}

class MakefileEngineTest : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        compiler = std::make_unique<GccCompiler>(getDefaultCompilerConfig());
        engine = std::make_unique<MakefileEngine>(getDefaultEngineConfig(), std::move(compiler), output);
    }

    static CompilerConfig getDefaultCompilerConfig()
    {
        return CompilerConfig{"c++17"};
    }

    static EngineConfig getDefaultEngineConfig()
    {
        return EngineConfig{"build"};
    }

    std::unique_ptr<AbstractCompiler> compiler; // NOLINT
    std::unique_ptr<MakefileEngine> engine;     // NOLINT

    std::ostringstream output; // NOLINT
};

TEST_F(MakefileEngineTest, build_NoTargets_GeneratesOnlyHeader)
{
    std::vector<BuildTarget> const targets;
    setupFiles(targets, getDefaultEngineConfig().build_path);

    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "clean:\n\trm -rf *.o\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_SingleExecutableSingleSource_GeneratesCorrectMakefile)
{
    std::vector<BuildTarget> const targets = {
        BuildTarget("main", common::TargetType::Executable, {"main.cpp"}, {}, {}, {}, {})};
    setupFiles(targets, getDefaultEngineConfig().build_path);

    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "main.o: ../main.cpp\n"
                                  "\tg++ -std=c++17 -c ../main.cpp -o main.o\n\n"
                                  "all: main\n"
                                  "main: main.o\n"
                                  "\tg++ main.o -o main\n\n"
                                  "clean:\n\trm -rf *.o main\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_SingleExecutableMultipleSources_GeneratesMultipleCompileRules)
{
    std::vector<BuildTarget> const targets = {
        BuildTarget("main", common::TargetType::Executable, {"main.cpp", "utils.cpp"}, {}, {}, {}, {})};
    setupFiles(targets, getDefaultEngineConfig().build_path);

    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "main.o: ../main.cpp\n"
                                  "\tg++ -std=c++17 -c ../main.cpp -o main.o\n\n"
                                  "utils.o: ../utils.cpp\n"
                                  "\tg++ -std=c++17 -c ../utils.cpp -o utils.o\n\n"
                                  "all: main\n"
                                  "main: main.o utils.o\n"
                                  "\tg++ main.o utils.o -o main\n\n"
                                  "clean:\n\trm -rf *.o main\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_MultipleExecutablesSingleSource_GeneratesMultipleExecutableRules)
{
    std::vector<BuildTarget> const targets = {
        BuildTarget("main1", common::TargetType::Executable, {"main1.cpp"}, {}, {}, {}, {}),
        BuildTarget("main2", common::TargetType::Executable, {"main2.cpp"}, {}, {}, {}, {})};
    setupFiles(targets, getDefaultEngineConfig().build_path);

    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "main1.o: ../main1.cpp\n"
                                  "\tg++ -std=c++17 -c ../main1.cpp -o main1.o\n\n"
                                  "all: main1\n"
                                  "main1: main1.o\n"
                                  "\tg++ main1.o -o main1\n\n"
                                  "main2.o: ../main2.cpp\n"
                                  "\tg++ -std=c++17 -c ../main2.cpp -o main2.o\n\n"
                                  "all: main2\n"
                                  "main2: main2.o\n"
                                  "\tg++ main2.o -o main2\n\n"
                                  "clean:\n\trm -rf *.o main1 main2\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest,
       build_MultipleExecutablesMultipleSources_GeneratesMultipleExecutableRulesWithMultipleCompileRules)
{
    std::vector<BuildTarget> const targets = {
        BuildTarget("main1", common::TargetType::Executable, {"main1.cpp", "utils1.cpp"}, {}, {}, {}, {}),
        BuildTarget("main2", common::TargetType::Executable, {"main2.cpp", "utils2.cpp"}, {}, {}, {}, {})};
    setupFiles(targets, getDefaultEngineConfig().build_path);

    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "main1.o: ../main1.cpp\n"
                                  "\tg++ -std=c++17 -c ../main1.cpp -o main1.o\n\n"
                                  "utils1.o: ../utils1.cpp\n"
                                  "\tg++ -std=c++17 -c ../utils1.cpp -o utils1.o\n\n"
                                  "all: main1\n"
                                  "main1: main1.o utils1.o\n"
                                  "\tg++ main1.o utils1.o -o main1\n\n"
                                  "main2.o: ../main2.cpp\n"
                                  "\tg++ -std=c++17 -c ../main2.cpp -o main2.o\n\n"
                                  "utils2.o: ../utils2.cpp\n"
                                  "\tg++ -std=c++17 -c ../utils2.cpp -o utils2.o\n\n"
                                  "all: main2\n"
                                  "main2: main2.o utils2.o\n"
                                  "\tg++ main2.o utils2.o -o main2\n\n"
                                  "clean:\n\trm -rf *.o main1 main2\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_ExecutableWithDependencies_PropagatesDependenciesToLinkCommand)
{
    BuildTarget lib("lib", common::TargetType::Library, {"lib.cpp"}, {}, {}, {}, {});
    BuildTarget main("main", common::TargetType::Executable, {"main.cpp"}, {}, {}, {}, {});

    main.addDependency(lib);

    std::vector<BuildTarget> const targets = {lib, main};
    setupFiles(targets, getDefaultEngineConfig().build_path);

    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "lib.o: ../lib.cpp\n"
                                  "\tg++ -std=c++17 -c ../lib.cpp -o lib.o\n\n"
                                  "main.o: ../main.cpp\n"
                                  "\tg++ -std=c++17 -c ../main.cpp -o main.o\n\n"
                                  "all: main\n"
                                  "main: main.o lib.o\n"
                                  "\tg++ main.o lib.o -o main\n\n"
                                  "clean:\n\trm -rf *.o main\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_ExecutableWithRecursiveDependencies_PropagatesAllDependenciesToLinkCommand)
{
    BuildTarget lib1("lib1", common::TargetType::Library, {"lib1.cpp"}, {}, {}, {}, {});
    BuildTarget lib2("lib2", common::TargetType::Library, {"lib2.cpp"}, {}, {}, {}, {});
    BuildTarget main("main", common::TargetType::Executable, {"main.cpp"}, {}, {}, {}, {});

    lib2.addDependency(lib1);
    main.addDependency(lib2);

    std::vector<BuildTarget> const targets = {lib1, lib2, main};
    setupFiles(targets, getDefaultEngineConfig().build_path);

    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "lib1.o: ../lib1.cpp\n"
                                  "\tg++ -std=c++17 -c ../lib1.cpp -o lib1.o\n\n"
                                  "lib2.o: ../lib2.cpp\n"
                                  "\tg++ -std=c++17 -c ../lib2.cpp -o lib2.o\n\n"
                                  "main.o: ../main.cpp\n"
                                  "\tg++ -std=c++17 -c ../main.cpp -o main.o\n\n"
                                  "all: main\n"
                                  "main: main.o lib2.o lib1.o\n"
                                  "\tg++ main.o lib2.o lib1.o -o main\n\n"
                                  "clean:\n\trm -rf *.o main\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_OnlyLibraries_GeneratesCompileRulesWithoutLinking)
{
    BuildTarget lib1("lib1", common::TargetType::Library, {"lib1.cpp"}, {}, {}, {}, {});
    BuildTarget lib2("lib2", common::TargetType::Library, {"lib2.cpp"}, {}, {}, {}, {});

    std::vector<BuildTarget> const targets = {lib1, lib2};
    setupFiles(targets, getDefaultEngineConfig().build_path);

    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "lib1.o: ../lib1.cpp\n"
                                  "\tg++ -std=c++17 -c ../lib1.cpp -o lib1.o\n\n"
                                  "lib2.o: ../lib2.cpp\n"
                                  "\tg++ -std=c++17 -c ../lib2.cpp -o lib2.o\n\n"
                                  "clean:\n\trm -rf *.o\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_DiamondDependencies_GeneratesOnlyUniqueRules)
{
    BuildTarget common_lib("common_lib", common::TargetType::Library, {"common_lib.cpp"}, {}, {}, {}, {});
    BuildTarget lib1("lib1", common::TargetType::Library, {"lib1.cpp"}, {}, {}, {}, {});
    BuildTarget lib2("lib2", common::TargetType::Library, {"lib2.cpp"}, {}, {}, {}, {});
    BuildTarget main("main", common::TargetType::Executable, {"main.cpp"}, {}, {}, {}, {});

    lib1.addDependency(common_lib);
    lib2.addDependency(common_lib);
    main.addDependency(lib1);
    main.addDependency(lib2);

    std::vector<BuildTarget> const targets = {common_lib, lib1, lib2, main};
    setupFiles(targets, getDefaultEngineConfig().build_path);

    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "common_lib.o: ../common_lib.cpp\n"
                                  "\tg++ -std=c++17 -c ../common_lib.cpp -o common_lib.o\n\n"
                                  "lib1.o: ../lib1.cpp\n"
                                  "\tg++ -std=c++17 -c ../lib1.cpp -o lib1.o\n\n"
                                  "lib2.o: ../lib2.cpp\n"
                                  "\tg++ -std=c++17 -c ../lib2.cpp -o lib2.o\n\n"
                                  "main.o: ../main.cpp\n"
                                  "\tg++ -std=c++17 -c ../main.cpp -o main.o\n\n"
                                  "all: main\n"
                                  "main: main.o lib1.o common_lib.o lib2.o\n"
                                  "\tg++ main.o lib1.o common_lib.o lib2.o -o main\n\n"
                                  "clean:\n\trm -rf *.o main\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_ExecutableWithCompileFlags_GeneratesCompileCommandWithFlags)
{
    BuildTarget main("main", common::TargetType::Executable, {"main.cpp"}, {}, {}, {"-O2", "-Wall"}, {});

    std::vector<BuildTarget> const targets = {main};
    setupFiles(targets, getDefaultEngineConfig().build_path);

    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "main.o: ../main.cpp\n"
                                  "\tg++ -std=c++17 -O2 -Wall -c ../main.cpp -o main.o\n\n"
                                  "all: main\n"
                                  "main: main.o\n"
                                  "\tg++ main.o -o main\n\n"
                                  "clean:\n\trm -rf *.o main\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_ExecutableWithLinkFlags_GeneratesLinkCommandWithFlags)
{
    BuildTarget main("main", common::TargetType::Executable, {"main.cpp"}, {}, {}, {}, {"-pthread"});

    std::vector<BuildTarget> const targets = {main};
    setupFiles(targets, getDefaultEngineConfig().build_path);

    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "main.o: ../main.cpp\n"
                                  "\tg++ -std=c++17 -c ../main.cpp -o main.o\n\n"
                                  "all: main\n"
                                  "main: main.o\n"
                                  "\tg++ -pthread main.o -o main\n\n"
                                  "clean:\n\trm -rf *.o main\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_NestedStructureWithIncludes_AddsIncludePathsToCompileCommands)
{
    BuildTarget lib("lib", common::TargetType::Library, {"lib.cpp"}, {"include/lib"}, {}, {}, {});
    BuildTarget main("main", common::TargetType::Executable, {"main.cpp"}, {"include/main"}, {}, {}, {});

    main.addDependency(lib);

    std::vector<BuildTarget> const targets = {lib, main};
    setupFiles(targets, getDefaultEngineConfig().build_path);

    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "lib.o: ../lib.cpp\n"
                                  "\tg++ -std=c++17 -Iinclude/lib -c ../lib.cpp -o lib.o\n\n"
                                  "main.o: ../main.cpp\n"
                                  "\tg++ -std=c++17 -Iinclude/main -c ../main.cpp -o main.o\n\n"
                                  "all: main\n"
                                  "main: main.o lib.o\n"
                                  "\tg++ main.o lib.o -o main\n\n"
                                  "clean:\n\trm -rf *.o main\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_NestedStructureWithSystemLibraries_PropagatesSystemLibrariesToLinkCommand)
{
    BuildTarget lib("lib", common::TargetType::Library, {"lib.cpp"}, {}, {"pthread"}, {}, {});
    BuildTarget main("main", common::TargetType::Executable, {"main.cpp"}, {}, {"ncurses"}, {}, {});

    main.addDependency(lib);

    std::vector<BuildTarget> const targets = {lib, main};
    setupFiles(targets, getDefaultEngineConfig().build_path);

    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "lib.o: ../lib.cpp\n"
                                  "\tg++ -std=c++17 -c ../lib.cpp -o lib.o\n\n"
                                  "main.o: ../main.cpp\n"
                                  "\tg++ -std=c++17 -c ../main.cpp -o main.o\n\n"
                                  "all: main\n"
                                  "main: main.o lib.o\n"
                                  "\tg++ main.o lib.o -o main -lncurses -lpthread\n\n"
                                  "clean:\n\trm -rf *.o main\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_NestedEngineBuildPath_GeneratesMakefileWithCorrectBuildPath)
{
    EngineConfig const custom_config{"dir/build"};
    compiler = std::make_unique<GccCompiler>(getDefaultCompilerConfig());
    engine = std::make_unique<MakefileEngine>(custom_config, std::move(compiler), output);

    BuildTarget main("main", common::TargetType::Executable, {"main.cpp"}, {}, {}, {}, {});

    std::vector<BuildTarget> const targets = {main};
    setupFiles(targets, custom_config.build_path);

    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "main.o: ../../main.cpp\n"
                                  "\tg++ -std=c++17 -c ../../main.cpp -o main.o\n\n"
                                  "all: main\n"
                                  "main: main.o\n"
                                  "\tg++ main.o -o main\n\n"
                                  "clean:\n\trm -rf *.o main\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_CustomCompilerCppStandard_GeneratesCompileCommandsWithCustomCppStandard)
{
    CompilerConfig const custom_compiler_config{"c++20"};
    compiler = std::make_unique<GccCompiler>(custom_compiler_config);
    engine = std::make_unique<MakefileEngine>(getDefaultEngineConfig(), std::move(compiler), output);

    BuildTarget main("main", common::TargetType::Executable, {"main.cpp"}, {}, {}, {}, {});

    std::vector<BuildTarget> const targets = {main};
    setupFiles(targets, getDefaultEngineConfig().build_path);

    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "main.o: ../main.cpp\n"
                                  "\tg++ -std=c++20 -c ../main.cpp -o main.o\n\n"
                                  "all: main\n"
                                  "main: main.o\n"
                                  "\tg++ main.o -o main\n\n"
                                  "clean:\n\trm -rf *.o main\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_DefaultStreamConstructor_CreatesMakefile)
{
    auto const* test_info = ::testing::UnitTest::GetInstance()->current_test_info();
    auto const temp_dir = fs::temp_directory_path() / ("buildsystem_test_" + std::string(test_info->name()));
    fs::remove_all(temp_dir);
    fs::create_directories(temp_dir);

    std::vector<BuildTarget> const targets{};

    fs::path expected_path = temp_dir / "Makefile";
    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "clean:\n\trm -rf *.o\n\n";

    { // Scope so engine gets destroyed after building and the file stream is flushed
        compiler = std::make_unique<GccCompiler>(getDefaultCompilerConfig());
        std::unique_ptr<MakefileEngine> file_engine =
            std::make_unique<MakefileEngine>(EngineConfig{temp_dir}, std::move(compiler));

        file_engine->build(targets);
    }

    EXPECT_TRUE(fs::exists(expected_path));
    EXPECT_EQ(normalizeNewlines(common::FileManager::readFile(expected_path)), expected_output);

    std::error_code erc;
    fs::remove_all(temp_dir, erc);
}