#include "compiler/abstract_compiler.hpp"
#include "engine/abstract_engine.hpp"
#include "file_manager.hpp"
#include "orchestrator.hpp"
#include <filesystem>
#include <gtest/gtest.h>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using orchestrator::Orchestrator;

class OrchestratorTest : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        original_dir_ = fs::current_path();

        auto const* test_info = ::testing::UnitTest::GetInstance()->current_test_info();
        temp_dir_ = fs::temp_directory_path() / ("orchestrator_test_" + std::string(test_info->name()));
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

    fs::path original_dir_; // NOLINT
    fs::path temp_dir_;     // NOLINT
};

TEST_F(OrchestratorTest, BuildWithoutInit_UsesDefaultValues)
{
    buildengine::CompilerConfig const default_compiler_config;
    buildengine::EngineConfig const default_engine_config;

    {
        Orchestrator orchestrator;
        writeTempFile("main.cpp", "data data data");
        orchestrator.createTarget("main", common::TargetType::Executable, {"main.cpp"}, {}, {}, {}, {}, {});
        orchestrator.build();
    }

    std::string const output = common::FileManager::readFile("Makefile");
    EXPECT_NE(output.find(default_compiler_config.cpp_standard), std::string::npos);
    EXPECT_NE(output.find(default_engine_config.build_path.string()), std::string::npos);
}

TEST_F(OrchestratorTest, EmptyProject_BuildsWithoutError)
{
    Orchestrator orchestrator;
    orchestrator.initProject("c++20", temp_dir_.string());

    EXPECT_NO_THROW(orchestrator.build());
}

TEST_F(OrchestratorTest, SingleExecutableTarget_BuildsAndEmitsTargetDetails)
{
    {
        Orchestrator orchestrator;
        orchestrator.initProject("c++20", temp_dir_.string());

        writeTempFile("src/main.cpp", "data data data");
        orchestrator.createTarget("app",
                                  common::TargetType::Executable, // Adjust enum value if named differently in common
                                  {"src/main.cpp"}, {"include"}, {}, {"pthread"}, {"-Wall", "-Wextra"}, {"-O2"});

        EXPECT_NO_THROW(orchestrator.build());
    }

    std::string const output = common::FileManager::readFile("Makefile");
    EXPECT_NE(output.find("app"), std::string::npos);
    EXPECT_NE(output.find("src/main.cpp"), std::string::npos);
}

TEST_F(OrchestratorTest, ValidTargetDependencyChain_BuildsSuccessfully)
{
    {
        Orchestrator orchestrator;
        orchestrator.initProject("c++20", temp_dir_.string());

        writeTempFile("src/core.cpp", "data data data");
        orchestrator.createTarget("core", common::TargetType::Library, {"src/core.cpp"}, {"include"}, {}, {}, {}, {});

        writeTempFile("src/main.cpp", "data data data");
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

    writeTempFile("self.cpp", "data data data");
    orchestrator.createTarget("self_lib", common::TargetType::Library, {"self.cpp"}, {}, {"self_lib"}, {}, {}, {});

    EXPECT_NO_THROW(orchestrator.build());
}

TEST_F(OrchestratorTest, UnknownDependency_ThrowsException)
{
    Orchestrator orchestrator;
    orchestrator.initProject("c++20", temp_dir_.string());

    writeTempFile("main.cpp", "data data data");
    orchestrator.createTarget("app", common::TargetType::Executable, {"main.cpp"}, {}, {"nonexistent_target"}, {}, {},
                              {});

    EXPECT_ANY_THROW(orchestrator.build());
}