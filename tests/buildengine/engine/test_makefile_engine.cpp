#include "build_target.hpp"
#include "compiler/abstract_compiler.hpp"
#include "compiler/gcc_compiler.hpp"
#include "engine/abstract_engine.hpp"
#include "engine/makefile_engine.hpp"
#include "file_manager.hpp"
#include "target_type.hpp"
#include <algorithm>
#include <filesystem>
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

class MakefileEngineTest : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        original_dir_ = fs::current_path();

        compiler = std::make_unique<GccCompiler>(getDefaultCompilerConfig());
        engine = std::make_unique<MakefileEngine>(getDefaultEngineConfig(), std::move(compiler), output);

        auto const* test_info = ::testing::UnitTest::GetInstance()->current_test_info();
        temp_dir_ = fs::temp_directory_path() / ("buildsystem_test_" + std::string(test_info->name()));
        fs::remove_all(temp_dir_);
        fs::create_directories(temp_dir_);

        fs::current_path(temp_dir_);
    }

    void TearDown() override
    {
        std::error_code erc;
        fs::current_path(original_dir_, erc);
        fs::remove_all(temp_dir_, erc);
    }

    fs::path writeTempFile(std::string_view filename, std::string_view content) const
    {
        fs::path const path = temp_dir_ / filename;
        std::ofstream output_(path, std::ios::binary); // NOLINT
        output_.write(content.data(), static_cast<std::streamsize>(content.size()));
        return path;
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

    fs::path original_dir_; // NOLINT
    fs::path temp_dir_;     // NOLINT
};

TEST_F(MakefileEngineTest, build_NoTargets_GeneratesOnlyHeader)
{
    std::vector<BuildTarget> targets;
    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "clean:\n\trm -rf build/*.o\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_SingleExecutableSingleSource_GeneratesCorrectMakefile)
{
    writeTempFile("main.cpp", "data data data");

    std::vector<BuildTarget> const targets = {
        BuildTarget("main", common::TargetType::Executable, {"main.cpp"}, {}, {}, {}, {})};
    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/main.o: main.cpp\n"
                                  "\tg++ -std=c++17 -c main.cpp -o build/main.o\n\n"
                                  "all: build/main\n"
                                  "build/main: build/main.o\n"
                                  "\tg++ build/main.o -o build/main\n\n"
                                  "clean:\n\trm -rf build/*.o build/main\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_SingleExecutableMultipleSources_GeneratesMultipleCompileRules)
{
    writeTempFile("main.cpp", "data data data");
    writeTempFile("utils.cpp", "data data data");

    std::vector<BuildTarget> const targets = {
        BuildTarget("main", common::TargetType::Executable, {"main.cpp", "utils.cpp"}, {}, {}, {}, {})};
    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/main.o: main.cpp\n"
                                  "\tg++ -std=c++17 -c main.cpp -o build/main.o\n\n"
                                  "build/utils.o: utils.cpp\n"
                                  "\tg++ -std=c++17 -c utils.cpp -o build/utils.o\n\n"
                                  "all: build/main\n"
                                  "build/main: build/main.o build/utils.o\n"
                                  "\tg++ build/main.o build/utils.o -o build/main\n\n"
                                  "clean:\n\trm -rf build/*.o build/main\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_MultipleExecutablesSingleSource_GeneratesMultipleExecutableRules)
{
    writeTempFile("main1.cpp", "data data data");
    writeTempFile("main2.cpp", "data data data");

    std::vector<BuildTarget> const targets = {
        BuildTarget("main1", common::TargetType::Executable, {"main1.cpp"}, {}, {}, {}, {}),
        BuildTarget("main2", common::TargetType::Executable, {"main2.cpp"}, {}, {}, {}, {})};

    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/main1.o: main1.cpp\n"
                                  "\tg++ -std=c++17 -c main1.cpp -o build/main1.o\n\n"
                                  "all: build/main1\n"
                                  "build/main1: build/main1.o\n"
                                  "\tg++ build/main1.o -o build/main1\n\n"
                                  "build/main2.o: main2.cpp\n"
                                  "\tg++ -std=c++17 -c main2.cpp -o build/main2.o\n\n"
                                  "all: build/main2\n"
                                  "build/main2: build/main2.o\n"
                                  "\tg++ build/main2.o -o build/main2\n\n"
                                  "clean:\n\trm -rf build/*.o build/main1 build/main2\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest,
       build_MultipleExecutablesMultipleSources_GeneratesMultipleExecutableRulesWithMultipleCompileRules)
{
    writeTempFile("main1.cpp", "data data data");
    writeTempFile("main2.cpp", "data data data");
    writeTempFile("utils1.cpp", "data data data");
    writeTempFile("utils2.cpp", "data data data");

    std::vector<BuildTarget> const targets = {
        BuildTarget("main1", common::TargetType::Executable, {"main1.cpp", "utils1.cpp"}, {}, {}, {}, {}),
        BuildTarget("main2", common::TargetType::Executable, {"main2.cpp", "utils2.cpp"}, {}, {}, {}, {})};

    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/main1.o: main1.cpp\n"
                                  "\tg++ -std=c++17 -c main1.cpp -o build/main1.o\n\n"
                                  "build/utils1.o: utils1.cpp\n"
                                  "\tg++ -std=c++17 -c utils1.cpp -o build/utils1.o\n\n"
                                  "all: build/main1\n"
                                  "build/main1: build/main1.o build/utils1.o\n"
                                  "\tg++ build/main1.o build/utils1.o -o build/main1\n\n"
                                  "build/main2.o: main2.cpp\n"
                                  "\tg++ -std=c++17 -c main2.cpp -o build/main2.o\n\n"
                                  "build/utils2.o: utils2.cpp\n"
                                  "\tg++ -std=c++17 -c utils2.cpp -o build/utils2.o\n\n"
                                  "all: build/main2\n"
                                  "build/main2: build/main2.o build/utils2.o\n"
                                  "\tg++ build/main2.o build/utils2.o -o build/main2\n\n"
                                  "clean:\n\trm -rf build/*.o build/main1 build/main2\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_ExecutableWithDependencies_PropagatesDependenciesToLinkCommand)
{
    writeTempFile("main.cpp", "data data data");
    writeTempFile("lib.cpp", "data data data");

    BuildTarget lib("lib", common::TargetType::Library, {"lib.cpp"}, {}, {}, {}, {});
    BuildTarget main("main", common::TargetType::Executable, {"main.cpp"}, {}, {}, {}, {});

    main.addDependency(lib);

    std::vector<BuildTarget> const targets = {lib, main};

    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/lib.o: lib.cpp\n"
                                  "\tg++ -std=c++17 -c lib.cpp -o build/lib.o\n\n"
                                  "build/main.o: main.cpp\n"
                                  "\tg++ -std=c++17 -c main.cpp -o build/main.o\n\n"
                                  "all: build/main\n"
                                  "build/main: build/main.o build/lib.o\n"
                                  "\tg++ build/main.o build/lib.o -o build/main\n\n"
                                  "clean:\n\trm -rf build/*.o build/main\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_ExecutableWithRecursiveDependencies_PropagatesAllDependenciesToLinkCommand)
{
    writeTempFile("main.cpp", "data data data");
    writeTempFile("lib1.cpp", "data data data");
    writeTempFile("lib2.cpp", "data data data");

    BuildTarget lib1("lib1", common::TargetType::Library, {"lib1.cpp"}, {}, {}, {}, {});
    BuildTarget lib2("lib2", common::TargetType::Library, {"lib2.cpp"}, {}, {}, {}, {});
    BuildTarget main("main", common::TargetType::Executable, {"main.cpp"}, {}, {}, {}, {});

    lib2.addDependency(lib1);
    main.addDependency(lib2);

    std::vector<BuildTarget> targets = {lib1, lib2, main};

    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/lib1.o: lib1.cpp\n"
                                  "\tg++ -std=c++17 -c lib1.cpp -o build/lib1.o\n\n"
                                  "build/lib2.o: lib2.cpp\n"
                                  "\tg++ -std=c++17 -c lib2.cpp -o build/lib2.o\n\n"
                                  "build/main.o: main.cpp\n"
                                  "\tg++ -std=c++17 -c main.cpp -o build/main.o\n\n"
                                  "all: build/main\n"
                                  "build/main: build/main.o build/lib2.o build/lib1.o\n"
                                  "\tg++ build/main.o build/lib2.o build/lib1.o -o build/main\n\n"
                                  "clean:\n\trm -rf build/*.o build/main\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_OnlyLibraries_GeneratesCompileRulesWithoutLinking)
{
    writeTempFile("lib1.cpp", "data data data");
    writeTempFile("lib2.cpp", "data data data");

    BuildTarget lib1("lib1", common::TargetType::Library, {"lib1.cpp"}, {}, {}, {}, {});
    BuildTarget lib2("lib2", common::TargetType::Library, {"lib2.cpp"}, {}, {}, {}, {});

    std::vector<BuildTarget> const targets = {lib1, lib2};

    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/lib1.o: lib1.cpp\n"
                                  "\tg++ -std=c++17 -c lib1.cpp -o build/lib1.o\n\n"
                                  "build/lib2.o: lib2.cpp\n"
                                  "\tg++ -std=c++17 -c lib2.cpp -o build/lib2.o\n\n"
                                  "clean:\n\trm -rf build/*.o\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_DiamondDependencies_GeneratesOnlyUniqueRules)
{
    writeTempFile("main.cpp", "data data data");
    writeTempFile("common_lib.cpp", "data data data");
    writeTempFile("lib1.cpp", "data data data");
    writeTempFile("lib2.cpp", "data data data");

    BuildTarget common_lib("common_lib", common::TargetType::Library, {"common_lib.cpp"}, {}, {}, {}, {});
    BuildTarget lib1("lib1", common::TargetType::Library, {"lib1.cpp"}, {}, {}, {}, {});
    BuildTarget lib2("lib2", common::TargetType::Library, {"lib2.cpp"}, {}, {}, {}, {});
    BuildTarget main("main", common::TargetType::Executable, {"main.cpp"}, {}, {}, {}, {});

    lib1.addDependency(common_lib);
    lib2.addDependency(common_lib);
    main.addDependency(lib1);
    main.addDependency(lib2);

    std::vector<BuildTarget> targets = {common_lib, lib1, lib2, main};

    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/common_lib.o: common_lib.cpp\n"
                                  "\tg++ -std=c++17 -c common_lib.cpp -o build/common_lib.o\n\n"
                                  "build/lib1.o: lib1.cpp\n"
                                  "\tg++ -std=c++17 -c lib1.cpp -o build/lib1.o\n\n"
                                  "build/lib2.o: lib2.cpp\n"
                                  "\tg++ -std=c++17 -c lib2.cpp -o build/lib2.o\n\n"
                                  "build/main.o: main.cpp\n"
                                  "\tg++ -std=c++17 -c main.cpp -o build/main.o\n\n"
                                  "all: build/main\n"
                                  "build/main: build/main.o build/lib1.o build/common_lib.o build/lib2.o\n"
                                  "\tg++ build/main.o build/lib1.o build/common_lib.o build/lib2.o -o build/main\n\n"
                                  "clean:\n\trm -rf build/*.o build/main\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_ExecutableWithCompileFlags_GeneratesCompileCommandWithFlags)
{
    writeTempFile("main.cpp", "data data data");

    BuildTarget main("main", common::TargetType::Executable, {"main.cpp"}, {}, {}, {"-O2", "-Wall"}, {});

    std::vector<BuildTarget> const targets = {main};

    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/main.o: main.cpp\n"
                                  "\tg++ -std=c++17 -O2 -Wall -c main.cpp -o build/main.o\n\n"
                                  "all: build/main\n"
                                  "build/main: build/main.o\n"
                                  "\tg++ build/main.o -o build/main\n\n"
                                  "clean:\n\trm -rf build/*.o build/main\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_ExecutableWithLinkFlags_GeneratesLinkCommandWithFlags)
{
    writeTempFile("main.cpp", "data data data");

    BuildTarget main("main", common::TargetType::Executable, {"main.cpp"}, {}, {}, {}, {"-pthread"});

    std::vector<BuildTarget> const targets = {main};

    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/main.o: main.cpp\n"
                                  "\tg++ -std=c++17 -c main.cpp -o build/main.o\n\n"
                                  "all: build/main\n"
                                  "build/main: build/main.o\n"
                                  "\tg++ -pthread build/main.o -o build/main\n\n"
                                  "clean:\n\trm -rf build/*.o build/main\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_NestedStructureWithIncludes_AddsIncludePathsToCompileCommands)
{
    writeTempFile("main.cpp", "data data data");
    writeTempFile("lib.cpp", "data data data");

    BuildTarget lib("lib", common::TargetType::Library, {"lib.cpp"}, {"include/lib"}, {}, {}, {});
    BuildTarget main("main", common::TargetType::Executable, {"main.cpp"}, {"include/main"}, {}, {}, {});

    main.addDependency(lib);

    std::vector<BuildTarget> const targets = {lib, main};

    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/lib.o: lib.cpp\n"
                                  "\tg++ -std=c++17 -Iinclude/lib -c lib.cpp -o build/lib.o\n\n"
                                  "build/main.o: main.cpp\n"
                                  "\tg++ -std=c++17 -Iinclude/main -c main.cpp -o build/main.o\n\n"
                                  "all: build/main\n"
                                  "build/main: build/main.o build/lib.o\n"
                                  "\tg++ build/main.o build/lib.o -o build/main\n\n"
                                  "clean:\n\trm -rf build/*.o build/main\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_NestedStructureWithSystemLibraries_PropagatesSystemLibrariesToLinkCommand)
{
    writeTempFile("main.cpp", "data data data");
    writeTempFile("lib.cpp", "data data data");

    BuildTarget lib("lib", common::TargetType::Library, {"lib.cpp"}, {}, {"pthread"}, {}, {});
    BuildTarget main("main", common::TargetType::Executable, {"main.cpp"}, {}, {"ncurses"}, {}, {});

    main.addDependency(lib);

    std::vector<BuildTarget> const targets = {lib, main};

    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/lib.o: lib.cpp\n"
                                  "\tg++ -std=c++17 -c lib.cpp -o build/lib.o\n\n"
                                  "build/main.o: main.cpp\n"
                                  "\tg++ -std=c++17 -c main.cpp -o build/main.o\n\n"
                                  "all: build/main\n"
                                  "build/main: build/main.o build/lib.o\n"
                                  "\tg++ build/main.o build/lib.o -o build/main -lncurses -lpthread\n\n"
                                  "clean:\n\trm -rf build/*.o build/main\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_CustomEngineBuildPath_GeneratesMakefileWithCustomBuildPath)
{
    EngineConfig const custom_config{"custom_build"};
    compiler = std::make_unique<GccCompiler>(getDefaultCompilerConfig());
    engine = std::make_unique<MakefileEngine>(custom_config, std::move(compiler), output);

    writeTempFile("main.cpp", "data data data");

    BuildTarget main("main", common::TargetType::Executable, {"main.cpp"}, {}, {}, {}, {});

    std::vector<BuildTarget> const targets = {main};

    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "custom_build/main.o: main.cpp\n"
                                  "\tg++ -std=c++17 -c main.cpp -o custom_build/main.o\n\n"
                                  "all: custom_build/main\n"
                                  "custom_build/main: custom_build/main.o\n"
                                  "\tg++ custom_build/main.o -o custom_build/main\n\n"
                                  "clean:\n\trm -rf custom_build/*.o custom_build/main\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_CustomCompilerCppStandard_GeneratesCompileCommandsWithCustomCppStandard)
{
    CompilerConfig const custom_compiler_config{"c++20"};
    compiler = std::make_unique<GccCompiler>(custom_compiler_config);
    engine = std::make_unique<MakefileEngine>(getDefaultEngineConfig(), std::move(compiler), output);

    writeTempFile("main.cpp", "data data data");

    BuildTarget main("main", common::TargetType::Executable, {"main.cpp"}, {}, {}, {}, {});

    std::vector<BuildTarget> const targets = {main};

    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/main.o: main.cpp\n"
                                  "\tg++ -std=c++20 -c main.cpp -o build/main.o\n\n"
                                  "all: build/main\n"
                                  "build/main: build/main.o\n"
                                  "\tg++ build/main.o -o build/main\n\n"
                                  "clean:\n\trm -rf build/*.o build/main\n\n";

    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_DefaultStreamConstructor_CreatesMakefile)
{
    std::vector<BuildTarget> const targets{};

    fs::path expected_path = "Makefile";
    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "clean:\n\trm -rf " +
                                  temp_dir_.string() + "/*.o\n\n";

    { // Scope so engine gets destroyed after building and the file stream is flushed
        compiler = std::make_unique<GccCompiler>(getDefaultCompilerConfig());
        std::unique_ptr<MakefileEngine> file_engine =
            std::make_unique<MakefileEngine>(EngineConfig{temp_dir_}, std::move(compiler));

        file_engine->build(targets);
    }

    EXPECT_TRUE(fs::exists(expected_path));
    EXPECT_EQ(normalizeNewlines(common::FileManager::readFile(expected_path)), expected_output);
}