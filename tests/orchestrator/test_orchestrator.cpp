#include "compiler/abstract_compiler.hpp"
#include "engine/abstract_engine.hpp"
#include "file_manager.hpp"
#include "orchestrator.hpp"
#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using orchestrator::Orchestrator;

std::string normalizeSlashes(std::string str)
{
    std::replace(str.begin(), str.end(), '\\', '/');
    return str;
}

class OrchestratorTest : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        original_dir_ = fs::current_path();

        auto const* test_info = ::testing::UnitTest::GetInstance()->current_test_info();
        temp_dir_ = fs::temp_directory_path() / ("orchestrator_test_" + std::string(test_info->name()));
        fs::remove_all(temp_dir_);
        fs::create_directories(temp_dir_ / "build");

        fs::current_path(temp_dir_);
    }

    void TearDown() override
    {
        std::error_code erc;

        fs::current_path(original_dir_, erc);
        fs::remove_all(temp_dir_, erc);
    }

    fs::path original_dir_; // NOLINT
    fs::path temp_dir_;     // NOLINT
};

TEST_F(OrchestratorTest, BuildWithoutInit_UsesDefaultValues)
{
    buildengine::CompilerConfig const default_compiler_config;
    buildengine::EngineConfig const default_engine_config;

    std::ofstream("main.cpp"); // NOLINT: Create main.cpp

    {
        Orchestrator orchestrator;

        orchestrator.createTarget("main", common::TargetType::Executable, {"main.cpp"}, {}, {}, {}, {}, {});
        orchestrator.build();
    }

    std::string const output = common::FileManager::readFile("build/Makefile");
    EXPECT_NE(output.find(default_compiler_config.cpp_standard), std::string::npos);
    EXPECT_NE(normalizeSlashes(output).find("../main.cpp"), std::string::npos); // Expect main.cpp to be one dir back
}

TEST_F(OrchestratorTest, EmptyProject_BuildsWithoutError)
{
    Orchestrator orchestrator;
    orchestrator.initProject("c++20", temp_dir_.string());

    EXPECT_NO_THROW(orchestrator.build());
}

TEST_F(OrchestratorTest, SingleExecutableTarget_BuildsAndEmitsTargetDetails)
{
    std::filesystem::create_directories("src");
    std::ofstream("src/main.cpp"); // NOLINT: Create main.cpp

    {
        Orchestrator orchestrator;
        orchestrator.initProject("c++20", temp_dir_.string());

        orchestrator.createTarget("app",
                                  common::TargetType::Executable, // Adjust enum value if named differently in common
                                  {"src/main.cpp"}, {"include"}, {}, {"pthread"}, {"-Wall", "-Wextra"}, {"-O2"});

        EXPECT_NO_THROW(orchestrator.build());
    }

    std::string const output = common::FileManager::readFile("Makefile");
    EXPECT_NE(output.find("app"), std::string::npos);
    EXPECT_NE(normalizeSlashes(output).find("src/main.cpp"), std::string::npos);
}

TEST_F(OrchestratorTest, ValidTargetDependencyChain_BuildsSuccessfully)
{
    {
        Orchestrator orchestrator;
        orchestrator.initProject("c++20", temp_dir_.string());

        orchestrator.createTarget("core", common::TargetType::Library, {"src/core.cpp"}, {"include"}, {}, {}, {}, {});

        orchestrator.createTarget("app", common::TargetType::Executable, {"src/main.cpp"}, {"include"}, {"core"}, {},
                                  {}, {});

        EXPECT_NO_THROW(orchestrator.build());
    }

    std::string const output = common::FileManager::readFile("Makefile");
    EXPECT_NE(output.find("core"), std::string::npos);
    EXPECT_NE(output.find("app"), std::string::npos);
}

TEST_F(OrchestratorTest, DirectCyclicDependency_ThrowsRuntimeError)
{
    Orchestrator orchestrator;
    orchestrator.initProject("c++20", temp_dir_.string());

    orchestrator.createTarget("lib_a", common::TargetType::Library, {"a.cpp"}, {}, {"lib_b"}, {}, {}, {});
    orchestrator.createTarget("lib_b", common::TargetType::Library, {"b.cpp"}, {}, {"lib_a"}, {}, {}, {});

    EXPECT_THROW(orchestrator.build(), std::runtime_error);
}

TEST_F(OrchestratorTest, IndirectThreeTargetCycle_ThrowsRuntimeError)
{
    Orchestrator orchestrator;
    orchestrator.initProject("c++20", temp_dir_.string());

    orchestrator.createTarget("a", common::TargetType::Library, {"a.cpp"}, {}, {"c"}, {}, {}, {});
    orchestrator.createTarget("b", common::TargetType::Library, {"b.cpp"}, {}, {"a"}, {}, {}, {});
    orchestrator.createTarget("c", common::TargetType::Library, {"c.cpp"}, {}, {"b"}, {}, {}, {});

    EXPECT_THROW(orchestrator.build(), std::runtime_error);
}

TEST_F(OrchestratorTest, SelfDependency_IgnoresSelfDependency)
{
    Orchestrator orchestrator;
    orchestrator.initProject("c++20", temp_dir_.string());

    orchestrator.createTarget("self_lib", common::TargetType::Library, {"self.cpp"}, {}, {"self_lib"}, {}, {}, {});

    EXPECT_NO_THROW(orchestrator.build());
}

TEST_F(OrchestratorTest, UnknownDependency_ThrowsException)
{
    Orchestrator orchestrator;
    orchestrator.initProject("c++20", temp_dir_.string());

    orchestrator.createTarget("app", common::TargetType::Executable, {"main.cpp"}, {}, {"nonexistent_target"}, {}, {},
                              {});

    EXPECT_ANY_THROW(orchestrator.build());
}