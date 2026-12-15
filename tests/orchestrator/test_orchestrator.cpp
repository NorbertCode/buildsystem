#include <filesystem>
#include <gtest/gtest.h>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "orchestrator.hpp"

namespace
{

namespace fs = std::filesystem;
using orchestrator::Orchestrator;

class OrchestratorTest : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        auto const* test_info = ::testing::UnitTest::GetInstance()->current_test_info();
        temp_dir_ = fs::temp_directory_path() / ("orchestrator_test_" + std::string(test_info->name()));
        fs::remove_all(temp_dir_);
        fs::create_directories(temp_dir_);

        // Redirect std::cout because initProject currently binds MakefileEngine to std::cout
        old_cout_buf_ = std::cout.rdbuf(cout_buffer_.rdbuf());
    }

    void TearDown() override
    {
        std::cout.rdbuf(old_cout_buf_);

        std::error_code erc;
        fs::remove_all(temp_dir_, erc);
    }

    std::string capturedStdout() const
    {
        return cout_buffer_.str();
    }

    fs::path temp_dir_;                      // NOLINT
    std::ostringstream cout_buffer_;         // NOLINT
    std::streambuf* old_cout_buf_ = nullptr; // NOLINT
};

TEST_F(OrchestratorTest, BuildWithoutInit_ThrowsRuntimeError)
{
    Orchestrator orchestrator;

    EXPECT_THROW(orchestrator.build(), std::runtime_error);
}

TEST_F(OrchestratorTest, EmptyProject_BuildsWithoutError)
{
    Orchestrator orchestrator;
    orchestrator.initProject("c++20", temp_dir_.string());

    EXPECT_NO_THROW(orchestrator.build());
}

TEST_F(OrchestratorTest, SingleExecutableTarget_BuildsAndEmitsTargetDetails)
{
    Orchestrator orchestrator;
    orchestrator.initProject("c++20", temp_dir_.string());

    orchestrator.createTarget("app",
                              common::TargetType::Executable, // Adjust enum value if named differently in common
                              {"src/main.cpp"}, {"include"}, {}, {"pthread"}, {"-Wall", "-Wextra"}, {"-O2"});

    EXPECT_NO_THROW(orchestrator.build());

    std::string const output = capturedStdout();
    EXPECT_NE(output.find("app"), std::string::npos);
    EXPECT_NE(output.find("src/main.cpp"), std::string::npos);
}

TEST_F(OrchestratorTest, ValidTargetDependencyChain_BuildsSuccessfully)
{
    Orchestrator orchestrator;
    orchestrator.initProject("c++20", temp_dir_.string());

    orchestrator.createTarget("core", common::TargetType::Library, {"src/core.cpp"}, {"include"}, {}, {}, {}, {});

    orchestrator.createTarget("app", common::TargetType::Executable, {"src/main.cpp"}, {"include"}, {"core"}, {}, {},
                              {});

    EXPECT_NO_THROW(orchestrator.build());

    std::string const output = capturedStdout();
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

} // namespace