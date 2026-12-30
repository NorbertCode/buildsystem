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
        fs::create_directories(path.parent_path());
        std::ofstream output_(path, std::ios::binary); // NOLINT

        EXPECT_TRUE(output_.is_open()) << path;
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

TEST_F(MakefileEngineTest, build_SingleExecutableSingleHeader_GeneratesMakefileWithHeader)
{
    writeTempFile("main.cpp", "#include \"utils.hpp\"\nsthidk");
    writeTempFile("utils.hpp", "data data data");

    std::vector<BuildTarget> const targets = {
        BuildTarget("main", common::TargetType::Executable, {"main.cpp"}, {}, {}, {}, {})};
    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/main.o: main.cpp utils.hpp\n"
                                  "\tg++ -std=c++17 -c main.cpp -o build/main.o\n\n"
                                  "all: build/main\n"
                                  "build/main: build/main.o\n"
                                  "\tg++ build/main.o -o build/main\n\n"
                                  "clean:\n\trm -rf build/*.o build/main\n\n";
    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_SingleExecutableMultipleHeaders_GeneratesMakefileWithHeaders)
{
    writeTempFile("main.cpp", "#include \"utils.hpp\"\n#include \"lib.hpp\"\nsthidk");
    writeTempFile("utils.hpp", "data data data");
    writeTempFile("lib.hpp", "data data data");

    std::vector<BuildTarget> const targets = {
        BuildTarget("main", common::TargetType::Executable, {"main.cpp"}, {}, {}, {}, {})};
    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/main.o: main.cpp utils.hpp lib.hpp\n"
                                  "\tg++ -std=c++17 -c main.cpp -o build/main.o\n\n"
                                  "all: build/main\n"
                                  "build/main: build/main.o\n"
                                  "\tg++ build/main.o -o build/main\n\n"
                                  "clean:\n\trm -rf build/*.o build/main\n\n";
    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_MultipleExecutablesMultipleHeaders_GeneratesMakefileWithHeaders)
{
    writeTempFile("main.cpp", "#include \"utils.hpp\"\nsthidk");
    writeTempFile("app.cpp", "#include \"lib.hpp\"\nsthidk");
    writeTempFile("utils.hpp", "data data data");
    writeTempFile("lib.hpp", "data data data");

    std::vector<BuildTarget> const targets = {
        BuildTarget("main", common::TargetType::Executable, {"main.cpp"}, {}, {}, {}, {}),
        BuildTarget("app", common::TargetType::Executable, {"app.cpp"}, {}, {}, {}, {})};
    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/main.o: main.cpp utils.hpp\n"
                                  "\tg++ -std=c++17 -c main.cpp -o build/main.o\n\n"
                                  "all: build/main\n"
                                  "build/main: build/main.o\n"
                                  "\tg++ build/main.o -o build/main\n\n"
                                  "build/app.o: app.cpp lib.hpp\n"
                                  "\tg++ -std=c++17 -c app.cpp -o build/app.o\n\n"
                                  "all: build/app\n"
                                  "build/app: build/app.o\n"
                                  "\tg++ build/app.o -o build/app\n\n"
                                  "clean:\n\trm -rf build/*.o build/main build/app\n\n";
    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_SingleExecutableNestedHeaders_GeneratesMakefileWithHeaders)
{
    writeTempFile("main.cpp", "#include \"utils.hpp\"\nsthidk");
    writeTempFile("utils.hpp", "#include \"lib.hpp\"\ndata data data");
    writeTempFile("lib.hpp", "data data data");

    std::vector<BuildTarget> const targets = {
        BuildTarget("main", common::TargetType::Executable, {"main.cpp"}, {}, {}, {}, {})};
    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/main.o: main.cpp utils.hpp lib.hpp\n"
                                  "\tg++ -std=c++17 -c main.cpp -o build/main.o\n\n"
                                  "all: build/main\n"
                                  "build/main: build/main.o\n"
                                  "\tg++ build/main.o -o build/main\n\n"
                                  "clean:\n\trm -rf build/*.o build/main\n\n";
    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_OnlyLibrariesNestedHeaders_GeneratesMakefileWithHeaders)
{
    writeTempFile("lib.cpp", "#include \"utils.hpp\"\nsthidk");
    writeTempFile("utils.hpp", "#include \"common.hpp\"\ndata data data");
    writeTempFile("common.hpp", "data data data");

    std::vector<BuildTarget> const targets = {
        BuildTarget("main", common::TargetType::Library, {"lib.cpp"}, {}, {}, {}, {})};
    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/lib.o: lib.cpp utils.hpp common.hpp\n"
                                  "\tg++ -std=c++17 -c lib.cpp -o build/lib.o\n\n"
                                  "clean:\n\trm -rf build/*.o\n\n";
    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_SingleExecutableIncludeDir_GeneratesMakefileWithIncludeHeader)
{
    writeTempFile("main.cpp", "#include \"utils.hpp\"\nsthidk");
    writeTempFile("include/utils.hpp", "data data data");

    std::vector<BuildTarget> const targets = {
        BuildTarget("main", common::TargetType::Executable, {"main.cpp"}, {"include"}, {}, {}, {})};
    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/main.o: main.cpp include/utils.hpp\n"
                                  "\tg++ -std=c++17 -Iinclude -c main.cpp -o build/main.o\n\n"
                                  "all: build/main\n"
                                  "build/main: build/main.o\n"
                                  "\tg++ build/main.o -o build/main\n\n"
                                  "clean:\n\trm -rf build/*.o build/main\n\n";
    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_SingleExecutableMultipleIncludeDirs_ResolvesByOrder)
{
    writeTempFile("main.cpp", "#include \"shared.hpp\"\n#include \"only_second.hpp\"\nsthidk");
    writeTempFile("inc1/shared.hpp", "#include \"only_first.hpp\"\n");
    writeTempFile("inc1/only_first.hpp", "data data data");
    writeTempFile("inc2/shared.hpp", "#include \"should_not_appear.hpp\"\n");
    writeTempFile("inc2/should_not_appear.hpp", "data data data");
    writeTempFile("inc2/only_second.hpp", "data data data");

    std::vector<BuildTarget> const targets = {
        BuildTarget("main", common::TargetType::Executable, {"main.cpp"}, {"inc1", "inc2"}, {}, {}, {})};
    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/main.o: main.cpp inc1/shared.hpp inc1/only_first.hpp inc2/only_second.hpp\n"
                                  "\tg++ -std=c++17 -Iinc1 -Iinc2 -c main.cpp -o build/main.o\n\n"
                                  "all: build/main\n"
                                  "build/main: build/main.o\n"
                                  "\tg++ build/main.o -o build/main\n\n"
                                  "clean:\n\trm -rf build/*.o build/main\n\n";
    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_SingleExecutableTransitiveIncludeAcrossDirs_ResolvesChain)
{
    writeTempFile("main.cpp", "#include \"a.hpp\"\nsthidk");
    writeTempFile("inc1/a.hpp", "#include \"b.hpp\"\n");
    writeTempFile("inc2/b.hpp", "#include \"c.hpp\"\n");
    writeTempFile("inc2/c.hpp", "data data data");

    std::vector<BuildTarget> const targets = {
        BuildTarget("main", common::TargetType::Executable, {"main.cpp"}, {"inc1", "inc2"}, {}, {}, {})};
    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/main.o: main.cpp inc1/a.hpp inc2/b.hpp inc2/c.hpp\n"
                                  "\tg++ -std=c++17 -Iinc1 -Iinc2 -c main.cpp -o build/main.o\n\n"
                                  "all: build/main\n"
                                  "build/main: build/main.o\n"
                                  "\tg++ build/main.o -o build/main\n\n"
                                  "clean:\n\trm -rf build/*.o build/main\n\n";
    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_SingleExecutableLocalHeaderShadowsIncludeDir_PrefersLocalHeader)
{
    writeTempFile("main.cpp", "#include \"config.hpp\"\nsthidk");
    writeTempFile("config.hpp", "#include \"local_only.hpp\"\n");
    writeTempFile("local_only.hpp", "data data data");
    writeTempFile("include/config.hpp", "#include \"inc_only.hpp\"\n");
    writeTempFile("include/inc_only.hpp", "data data data");

    std::vector<BuildTarget> const targets = {
        BuildTarget("main", common::TargetType::Executable, {"main.cpp"}, {"include"}, {}, {}, {})};
    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/main.o: main.cpp config.hpp local_only.hpp\n"
                                  "\tg++ -std=c++17 -Iinclude -c main.cpp -o build/main.o\n\n"
                                  "all: build/main\n"
                                  "build/main: build/main.o\n"
                                  "\tg++ build/main.o -o build/main\n\n"
                                  "clean:\n\trm -rf build/*.o build/main\n\n";
    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_SingleExecutableNonexistentHeaders_IgnoresMissingAndSystemHeaders)
{
    writeTempFile("main.cpp", "#include <vector>\n#include \"missing.hpp\"\n#include \"utils.hpp\"\nsthidk");
    writeTempFile("utils.hpp", "data data data");

    std::vector<BuildTarget> const targets = {
        BuildTarget("main", common::TargetType::Executable, {"main.cpp"}, {}, {}, {}, {})};
    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/main.o: main.cpp utils.hpp\n"
                                  "\tg++ -std=c++17 -c main.cpp -o build/main.o\n\n"
                                  "all: build/main\n"
                                  "build/main: build/main.o\n"
                                  "\tg++ build/main.o -o build/main\n\n"
                                  "clean:\n\trm -rf build/*.o build/main\n\n";
    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_SingleExecutableNonexistentIncludeDir_DoesNotFail)
{
    writeTempFile("main.cpp", "#include \"utils.hpp\"\n#include \"missing.hpp\"\nsthidk");
    writeTempFile("utils.hpp", "data data data");

    std::vector<BuildTarget> const targets = {
        BuildTarget("main", common::TargetType::Executable, {"main.cpp"}, {"does_not_exist"}, {}, {}, {})};
    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/main.o: main.cpp utils.hpp\n"
                                  "\tg++ -std=c++17 -Idoes_not_exist -c main.cpp -o build/main.o\n\n"
                                  "all: build/main\n"
                                  "build/main: build/main.o\n"
                                  "\tg++ build/main.o -o build/main\n\n"
                                  "clean:\n\trm -rf build/*.o build/main\n\n";
    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_SingleExecutableCyclicHeaders_BreaksCycleWithoutDuplicates)
{
    writeTempFile("main.cpp", "#include \"a.hpp\"\nsthidk");
    writeTempFile("a.hpp", "#include \"b.hpp\"\n");
    writeTempFile("b.hpp", "#include \"a.hpp\"\n#include \"c.hpp\"\n");
    writeTempFile("c.hpp", "data data data");

    std::vector<BuildTarget> const targets = {
        BuildTarget("main", common::TargetType::Executable, {"main.cpp"}, {}, {}, {}, {})};
    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/main.o: main.cpp a.hpp b.hpp c.hpp\n"
                                  "\tg++ -std=c++17 -c main.cpp -o build/main.o\n\n"
                                  "all: build/main\n"
                                  "build/main: build/main.o\n"
                                  "\tg++ build/main.o -o build/main\n\n"
                                  "clean:\n\trm -rf build/*.o build/main\n\n";
    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_SingleExecutableSelfAndSourceCycle_DoesNotLoopOrDuplicate)
{
    writeTempFile("main.cpp", "#include \"utils.hpp\"\nsthidk");
    writeTempFile("utils.hpp", "#include \"utils.hpp\"\n#include \"main.cpp\"\n");

    std::vector<BuildTarget> const targets = {
        BuildTarget("main", common::TargetType::Executable, {"main.cpp"}, {}, {}, {}, {})};
    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/main.o: main.cpp utils.hpp\n"
                                  "\tg++ -std=c++17 -c main.cpp -o build/main.o\n\n"
                                  "all: build/main\n"
                                  "build/main: build/main.o\n"
                                  "\tg++ build/main.o -o build/main\n\n"
                                  "clean:\n\trm -rf build/*.o build/main\n\n";
    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_SingleExecutableDiamondHeaders_DeduplicatesSharedHeader)
{
    writeTempFile("main.cpp", "#include \"a.hpp\"\n#include \"b.hpp\"\nsthidk");
    writeTempFile("a.hpp", "#include \"common.hpp\"\n");
    writeTempFile("b.hpp", "#include \"common.hpp\"\n");
    writeTempFile("common.hpp", "data data data");

    std::vector<BuildTarget> const targets = {
        BuildTarget("main", common::TargetType::Executable, {"main.cpp"}, {}, {}, {}, {})};
    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/main.o: main.cpp a.hpp common.hpp b.hpp\n"
                                  "\tg++ -std=c++17 -c main.cpp -o build/main.o\n\n"
                                  "all: build/main\n"
                                  "build/main: build/main.o\n"
                                  "\tg++ build/main.o -o build/main\n\n"
                                  "clean:\n\trm -rf build/*.o build/main\n\n";
    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_SingleExecutableRelativeNestedPaths_NormalizesAndResolvesFromHeaderDir)
{
    writeTempFile("main.cpp", "#include \"sub/a.hpp\"\nsthidk");
    writeTempFile("sub/a.hpp", "#include \"b.hpp\"\n#include \"../common.hpp\"\n");
    writeTempFile("sub/b.hpp", "data data data");
    writeTempFile("common.hpp", "data data data");

    std::vector<BuildTarget> const targets = {
        BuildTarget("main", common::TargetType::Executable, {"main.cpp"}, {}, {}, {}, {})};
    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/main.o: main.cpp sub/a.hpp sub/b.hpp common.hpp\n"
                                  "\tg++ -std=c++17 -c main.cpp -o build/main.o\n\n"
                                  "all: build/main\n"
                                  "build/main: build/main.o\n"
                                  "\tg++ build/main.o -o build/main\n\n"
                                  "clean:\n\trm -rf build/*.o build/main\n\n";
    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_SingleExecutableSameHeaderDifferentSpellings_DeduplicatesCanonicalPath)
{
    writeTempFile("main.cpp", "#include \"common.hpp\"\n#include \"sub/a.hpp\"\nsthidk");
    writeTempFile("include/common.hpp", "data data data");
    writeTempFile("sub/a.hpp", "#include \"../include/common.hpp\"\n");

    std::vector<BuildTarget> const targets = {
        BuildTarget("main", common::TargetType::Executable, {"main.cpp"}, {"include"}, {}, {}, {})};
    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/main.o: main.cpp include/common.hpp sub/a.hpp\n"
                                  "\tg++ -std=c++17 -Iinclude -c main.cpp -o build/main.o\n\n"
                                  "all: build/main\n"
                                  "build/main: build/main.o\n"
                                  "\tg++ build/main.o -o build/main\n\n"
                                  "clean:\n\trm -rf build/*.o build/main\n\n";
    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_MultipleExecutablesSharedHeader_IncludesHeaderInEachRule)
{
    writeTempFile("main.cpp", "#include \"common.hpp\"\nsthidk");
    writeTempFile("app.cpp", "#include \"common.hpp\"\nsthidk");
    writeTempFile("common.hpp", "data data data");

    std::vector<BuildTarget> const targets = {
        BuildTarget("main", common::TargetType::Executable, {"main.cpp"}, {}, {}, {}, {}),
        BuildTarget("app", common::TargetType::Executable, {"app.cpp"}, {}, {}, {}, {})};
    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/main.o: main.cpp common.hpp\n"
                                  "\tg++ -std=c++17 -c main.cpp -o build/main.o\n\n"
                                  "all: build/main\n"
                                  "build/main: build/main.o\n"
                                  "\tg++ build/main.o -o build/main\n\n"
                                  "build/app.o: app.cpp common.hpp\n"
                                  "\tg++ -std=c++17 -c app.cpp -o build/app.o\n\n"
                                  "all: build/app\n"
                                  "build/app: build/app.o\n"
                                  "\tg++ build/app.o -o build/app\n\n"
                                  "clean:\n\trm -rf build/*.o build/main build/app\n\n";
    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_MultipleSourcesSharedHeader_IncludesHeaderInEachRule)
{
    writeTempFile("main.cpp", "#include \"common.hpp\"\nsthidk");
    writeTempFile("sort.cpp", "#include \"common.hpp\"\nsthidk");
    writeTempFile("common.hpp", "data data data");

    std::vector<BuildTarget> const targets = {
        BuildTarget("main", common::TargetType::Executable, {"main.cpp", "sort.cpp"}, {}, {}, {}, {})};
    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/main.o: main.cpp common.hpp\n"
                                  "\tg++ -std=c++17 -c main.cpp -o build/main.o\n\n"
                                  "build/sort.o: sort.cpp common.hpp\n"
                                  "\tg++ -std=c++17 -c sort.cpp -o build/sort.o\n\n"
                                  "all: build/main\n"
                                  "build/main: build/main.o build/sort.o\n"
                                  "\tg++ build/main.o build/sort.o -o build/main\n\n"
                                  "clean:\n\trm -rf build/*.o build/main\n\n";
    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}

TEST_F(MakefileEngineTest, build_SingleExecutableSingleIncorrectHeader_IgnoresIncorrectHeader)
{
    writeTempFile("main.cpp", "#include \"common\"\n#include \"common.hpp\"\nsthidk");
    writeTempFile("common.hpp", "data data data");

    std::vector<BuildTarget> const targets = {
        BuildTarget("main", common::TargetType::Executable, {"main.cpp"}, {}, {}, {}, {})};
    std::string expected_output = ".DEFAULT_GOAL := all\n"
                                  ".PHONY: all clean\n\n"
                                  "build/main.o: main.cpp common.hpp\n"
                                  "\tg++ -std=c++17 -c main.cpp -o build/main.o\n\n"
                                  "all: build/main\n"
                                  "build/main: build/main.o\n"
                                  "\tg++ build/main.o -o build/main\n\n"
                                  "clean:\n\trm -rf build/*.o build/main\n\n";
    engine->build(targets);

    EXPECT_EQ(normalizeSlashes(output.str()), expected_output);
}