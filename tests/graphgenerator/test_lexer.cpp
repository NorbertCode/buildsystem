#include "file_manager.hpp"
#include "lexer/lexer.hpp"
#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>
#include <system_error>
#include <vector>

namespace fs = std::filesystem;
using common::FileManager;
using namespace graphgenerator;

class ReadFileTest : public ::testing::Test
{
  protected:
    void SetUp() override
    {
        auto const* test_info = ::testing::UnitTest::GetInstance()->current_test_info();
        temp_dir_ = fs::temp_directory_path() / ("buildsystem_test_" + std::string(test_info->name()));
        fs::remove_all(temp_dir_);
        fs::create_directories(temp_dir_);
    }

    void TearDown() override
    {
        std::error_code erc;
        fs::remove_all(temp_dir_, erc);
    }
    [[nodiscard]] fs::path writeTempFile(std::string_view filename, std::string_view content) const
    {
        fs::path const path = temp_dir_ / filename;
        std::ofstream output(path, std::ios::binary); // NOLINT
        output.write(content.data(), static_cast<std::streamsize>(content.size()));
        return path;
    }

    fs::path temp_dir_; // NOLINT
};

TEST(LexerTest, EmptySource_ReturnsEmpty)
{
    EXPECT_TRUE(scanIncludes("").empty());
}

TEST(LexerTest, NoIncludes_ReturnsEmpty)
{
    constexpr char const* kSource = R"cpp(
        int main()
        {
            return 0;
        }
    )cpp";

    EXPECT_TRUE(scanIncludes(kSource).empty());
}

TEST(LexerTest, SingleQuotedInclude_ExtractsPath)
{
    constexpr char const* kSource = R"cpp(#include "dag.hpp")cpp";

    EXPECT_EQ(scanIncludes(kSource), (std::vector<fs::path>{"dag.hpp"}));
}

TEST(LexerTest, MultipleQuotedIncludes_PreservesOrderAndRelativePaths)
{
    constexpr char const* kSource = R"cpp(
        #include "dag.hpp"
        #include "graphgenerator/topological_sort.hpp"
        #include "../common/target_node.hpp"
    )cpp";

    std::vector<fs::path> const expected{"dag.hpp", "graphgenerator/topological_sort.hpp", "../common/target_node.hpp"};

    EXPECT_EQ(scanIncludes(kSource), expected);
}

TEST(LexerTest, SystemIncludes_AreIgnored)
{
    constexpr char const* kSource = R"cpp(
        #include <vector>
        #include <filesystem>
        #include "local_header.hpp"
        #include <gtest/gtest.h>
    )cpp";

    EXPECT_EQ(scanIncludes(kSource), (std::vector<fs::path>{"local_header.hpp"}));
}

TEST(LexerTest, PreprocessorWhitespaceAndTrailingComments_AreHandled)
{
    constexpr char const* kSource = "   #include \"leading_spaces.hpp\"\n"
                                    "\t#\tinclude\t\"tabs_around_keyword.hpp\"\n"
                                    "#   include   \"extra_spaces.hpp\" // trailing line comment\n"
                                    "#include \"block_after.hpp\" /* trailing block comment */\n";

    std::vector<fs::path> const expected{"leading_spaces.hpp", "tabs_around_keyword.hpp", "extra_spaces.hpp",
                                         "block_after.hpp"};

    EXPECT_EQ(scanIncludes(kSource), expected);
}

TEST(LexerTest, LineAndBlockComments_AreIgnored)
{
    constexpr char const* kSource = R"cpp(
        // #include "line_commented.hpp"
        /* #include "single_line_block.hpp" */
        /*
            #include "multi_line_block_1.hpp"
            #include "multi_line_block_2.hpp"
        */
        #include "real_include.hpp"
    )cpp";

    EXPECT_EQ(scanIncludes(kSource), (std::vector<fs::path>{"real_include.hpp"}));
}

TEST(LexerTest, StringLiteralsWithEscapedQuotes_AreIgnored)
{
    constexpr char const* kSource = "const char* simple = \"#include \\\"fake1.hpp\\\"\";\n"
                                    "const char* multiline = \"escaped quote \\\" \\\n"
                                    "#include \\\"fake2.hpp\\\"\";\n"
                                    "#include \"actual.hpp\"\n";

    EXPECT_EQ(scanIncludes(kSource), (std::vector<fs::path>{"actual.hpp"}));
}

TEST(LexerTest, OtherPreprocessorDirectives_AreIgnored)
{
    constexpr char const* kSource = R"cpp(
        #pragma once
        #ifndef MY_HEADER_HPP
        #define MY_HEADER_HPP
        #define HEADER_NAME "not_an_include.hpp"
        #include "valid.hpp"
        #endif
    )cpp";

    EXPECT_EQ(scanIncludes(kSource), (std::vector<fs::path>{"valid.hpp"}));
}

TEST(LexerTest, HashNotAtLineStart_IsIgnored)
{
    constexpr char const* kSource = R"cpp(
        int x = 42; #include "mid_line.hpp"
    )cpp";

    EXPECT_TRUE(scanIncludes(kSource).empty());
}

TEST(LexerTest, MalformedOrUnterminatedIncludes_DoNotCrashOrMatch)
{
    constexpr char const* kSource = "#include\n"
                                    "#include   \n"
                                    "#include \"unterminated_newline.hpp\n"
                                    "#include <unterminated_system.hpp\n"
                                    "#include \"unterminated_eof.hpp";

    EXPECT_TRUE(scanIncludes(kSource).empty());
}

TEST(LexerTest, WindowsCrlfLineEndings_AreHandled)
{
    constexpr char const* kSource = "#include \"first.hpp\"\r\n"
                                    "// #include \"commented.hpp\"\r\n"
                                    "#include \"second.hpp\"\r\n";

    std::vector<fs::path> const expected{"first.hpp", "second.hpp"};
    EXPECT_EQ(scanIncludes(kSource), expected);
}

TEST_F(ReadFileTest, ValidFile_ReturnsExactContent)
{
    std::string const expected = "#include \"dag.hpp\"\n"
                                 "int main() { return 0; }\n";
    fs::path const file = writeTempFile("main.cpp", expected);

    EXPECT_EQ(FileManager::readFile(file), expected);
}

TEST_F(ReadFileTest, EmptyFile_ReturnsEmptyString)
{
    fs::path const file = writeTempFile("empty.hpp", "");

    EXPECT_TRUE(FileManager::readFile(file).empty());
}

TEST_F(ReadFileTest, BinaryAndCrlfBytes_AreNotAltered)
{
    std::string const expected("line1\r\nline2\0with_null\r\n", 24);
    fs::path const file = writeTempFile("raw.bin", expected);

    EXPECT_EQ(FileManager::readFile(file), expected);
}

TEST_F(ReadFileTest, NonExistentFile_ThrowsRuntimeError)
{
    fs::path const missing = temp_dir_ / "does_not_exist.cpp";

    EXPECT_THROW((void)FileManager::readFile(missing), std::runtime_error);
}

TEST_F(ReadFileTest, DirectoryPath_ThrowsError)
{
    EXPECT_THROW((void)FileManager::readFile(temp_dir_), std::runtime_error);
}