#include "build_target.hpp"
#include "compiler/gcc_compiler.hpp"
#include <gtest/gtest.h>

buildengine::CompilerConfig const example_config{"c++17"};

TEST(GccCompilerTest, generateCompileCommand_NoFlagsNoIncludes_ReturnsCorrectCommand)
{
    buildengine::GccCompiler const compiler(example_config);
    buildengine::BuildTarget const target("test_target", common::TargetType::Executable, {}, {}, {}, {}, {});

    std::filesystem::path const source_file = "main.cpp";
    std::filesystem::path const object_file = "main.o";

    auto const command = compiler.generateCompileCommand(source_file, object_file, target);

    ASSERT_EQ(command.size(), 6);
    EXPECT_EQ(command[0], "g++");
    EXPECT_EQ(command[1], "-std=c++17");
    EXPECT_EQ(command[2], "-c");
    EXPECT_EQ(command[3], "main.cpp");
    EXPECT_EQ(command[4], "-o");
    EXPECT_EQ(command[5], "main.o");
}

TEST(GccCompilerTest, generateCompileCommand_WithCompileFlags_ReturnsCommandWithFlags)
{
    buildengine::GccCompiler const compiler(example_config);
    buildengine::BuildTarget const target("test_target", common::TargetType::Executable, {}, {}, {},
                                          {"-Wall", "-Wextra"}, {});

    std::filesystem::path const source_file = "main.cpp";
    std::filesystem::path const object_file = "main.o";

    auto const command = compiler.generateCompileCommand(source_file, object_file, target);

    ASSERT_EQ(command.size(), 8);
    EXPECT_EQ(command[0], "g++");
    EXPECT_EQ(command[1], "-std=c++17");
    EXPECT_EQ(command[2], "-Wall");
    EXPECT_EQ(command[3], "-Wextra");
    EXPECT_EQ(command[4], "-c");
    EXPECT_EQ(command[5], "main.cpp");
    EXPECT_EQ(command[6], "-o");
    EXPECT_EQ(command[7], "main.o");
}

TEST(GccCompilerTest, generateCompileCommand_WithIncludes_ReturnsCommandWithIncludes)
{
    buildengine::GccCompiler const compiler(example_config);
    buildengine::BuildTarget const target("test_target", common::TargetType::Executable, {}, {"include"}, {}, {}, {});

    std::filesystem::path const source_file = "main.cpp";
    std::filesystem::path const object_file = "main.o";

    auto const command = compiler.generateCompileCommand(source_file, object_file, target);

    ASSERT_EQ(command.size(), 7);
    EXPECT_EQ(command[0], "g++");
    EXPECT_EQ(command[1], "-std=c++17");
    EXPECT_EQ(command[2], "-Iinclude");
    EXPECT_EQ(command[3], "-c");
    EXPECT_EQ(command[4], "main.cpp");
    EXPECT_EQ(command[5], "-o");
    EXPECT_EQ(command[6], "main.o");
}

TEST(GccCompilerTest, generateCompileCommand_WithCompileFlagsAndIncludes_ReturnsCommandWithFlagsAndIncludes)
{
    buildengine::GccCompiler const compiler(example_config);
    buildengine::BuildTarget const target("test_target", common::TargetType::Executable, {}, {"include"}, {},
                                          {"-Wall", "-Wextra"}, {});

    std::filesystem::path const source_file = "main.cpp";
    std::filesystem::path const object_file = "main.o";

    auto const command = compiler.generateCompileCommand(source_file, object_file, target);

    ASSERT_EQ(command.size(), 9);
    EXPECT_EQ(command[0], "g++");
    EXPECT_EQ(command[1], "-std=c++17");
    EXPECT_EQ(command[2], "-Wall");
    EXPECT_EQ(command[3], "-Wextra");
    EXPECT_EQ(command[4], "-Iinclude");
    EXPECT_EQ(command[5], "-c");
    EXPECT_EQ(command[6], "main.cpp");
    EXPECT_EQ(command[7], "-o");
    EXPECT_EQ(command[8], "main.o");
}

TEST(GccCompilerTest, generateLinkCommand_NoLinkFlagsNoLibraries_ReturnsCorrectCommand)
{
    buildengine::GccCompiler const compiler(example_config);
    buildengine::BuildTarget const target("test_target", common::TargetType::Executable, {}, {}, {}, {}, {});

    std::vector<std::filesystem::path> const object_files = {"main.o", "utils.o"};
    std::filesystem::path const output_file = "output_executable";

    auto const command = compiler.generateLinkCommand(object_files, output_file, target);

    ASSERT_EQ(command.size(), 5);
    EXPECT_EQ(command[0], "g++");
    EXPECT_EQ(command[1], "main.o");
    EXPECT_EQ(command[2], "utils.o");
    EXPECT_EQ(command[3], "-o");
    EXPECT_EQ(command[4], "output_executable");
}

TEST(GccCompilerTest, generateLinkCommand_WithLinkFlagsNoLibraries_ReturnsCommandWithFlags)
{
    buildengine::GccCompiler const compiler(example_config);
    buildengine::BuildTarget const target("test_target", common::TargetType::Executable, {}, {}, {}, {},
                                          {"-fsanitize=address"});

    std::vector<std::filesystem::path> const object_files = {"main.o", "utils.o"};
    std::filesystem::path const output_file = "output";

    auto const command = compiler.generateLinkCommand(object_files, output_file, target);

    ASSERT_EQ(command.size(), 6);
    EXPECT_EQ(command[0], "g++");
    EXPECT_EQ(command[1], "-fsanitize=address");
    EXPECT_EQ(command[2], "main.o");
    EXPECT_EQ(command[3], "utils.o");
    EXPECT_EQ(command[4], "-o");
    EXPECT_EQ(command[5], "output");
}

TEST(GccCompilerTest, generateLinkCommand_NoLinkFlagsWithLibraries_ReturnsCommandWithLibraries)
{
    buildengine::GccCompiler const compiler(example_config);
    buildengine::BuildTarget const target("test_target", common::TargetType::Executable, {}, {}, {"pthread"}, {}, {});

    std::vector<std::filesystem::path> const object_files = {"main.o", "utils.o"};
    std::filesystem::path const output_file = "output";

    auto const command = compiler.generateLinkCommand(object_files, output_file, target);

    ASSERT_EQ(command.size(), 6);
    EXPECT_EQ(command[0], "g++");
    EXPECT_EQ(command[1], "main.o");
    EXPECT_EQ(command[2], "utils.o");
    EXPECT_EQ(command[3], "-o");
    EXPECT_EQ(command[4], "output");
    EXPECT_EQ(command[5], "-lpthread");
}

TEST(GccCompilerTest, generateLinkCommand_NoLinkFlagsWithNestedLibraries_ReturnsCommandWithAllLibraries)
{
    buildengine::GccCompiler const compiler(example_config);

    buildengine::BuildTarget target("test_target", common::TargetType::Executable, {}, {}, {"ncurses"}, {}, {});
    buildengine::BuildTarget const dependency("test_dependency", common::TargetType::Library, {}, {}, {"pthread"}, {},
                                              {});

    target.addDependency(dependency);

    std::vector<std::filesystem::path> const object_files = {"main.o", "utils.o"};
    std::filesystem::path const output_file = "output";

    auto const command = compiler.generateLinkCommand(object_files, output_file, target);

    ASSERT_EQ(command.size(), 7);
    EXPECT_EQ(command[0], "g++");
    EXPECT_EQ(command[1], "main.o");
    EXPECT_EQ(command[2], "utils.o");
    EXPECT_EQ(command[3], "-o");
    EXPECT_EQ(command[4], "output");
    EXPECT_EQ(command[5], "-lncurses");
    EXPECT_EQ(command[6], "-lpthread");
}

TEST(GccCompilerTest, generateLinkCommand_DeeplyNestedLibraries_LibraryOrderIsFromLeastToMostNested)
{
    buildengine::GccCompiler const compiler(example_config);

    buildengine::BuildTarget target("test_target", common::TargetType::Executable, {}, {}, {"A"}, {}, {});
    buildengine::BuildTarget dependency1("test_dependency1", common::TargetType::Library, {}, {}, {"B"}, {}, {});
    buildengine::BuildTarget const dependency2("test_dependency2", common::TargetType::Library, {}, {}, {"C"}, {}, {});

    dependency1.addDependency(dependency2);
    target.addDependency(dependency1);

    std::vector<std::filesystem::path> const object_files = {"main.o", "utils.o"};
    std::filesystem::path const output_file = "output";

    auto const command = compiler.generateLinkCommand(object_files, output_file, target);

    ASSERT_EQ(command.size(), 8);
    EXPECT_EQ(command[0], "g++");
    EXPECT_EQ(command[1], "main.o");
    EXPECT_EQ(command[2], "utils.o");
    EXPECT_EQ(command[3], "-o");
    EXPECT_EQ(command[4], "output");
    EXPECT_EQ(command[5], "-lA");
    EXPECT_EQ(command[6], "-lB");
    EXPECT_EQ(command[7], "-lC");
}

TEST(GccCompilerTest, generateLinkCommand_WithLinkFlagsWithLibraries_ReturnsCommandWithFlagsAndLibraries)
{
    buildengine::GccCompiler const compiler(example_config);
    buildengine::BuildTarget const target("test_target", common::TargetType::Executable, {}, {}, {"pthread"}, {},
                                          {"-fsanitize=address"});

    std::vector<std::filesystem::path> const object_files = {"main.o", "utils.o"};
    std::filesystem::path const output_file = "output";

    auto const command = compiler.generateLinkCommand(object_files, output_file, target);

    ASSERT_EQ(command.size(), 7);
    EXPECT_EQ(command[0], "g++");
    EXPECT_EQ(command[1], "-fsanitize=address");
    EXPECT_EQ(command[2], "main.o");
    EXPECT_EQ(command[3], "utils.o");
    EXPECT_EQ(command[4], "-o");
    EXPECT_EQ(command[5], "output");
    EXPECT_EQ(command[6], "-lpthread");
}