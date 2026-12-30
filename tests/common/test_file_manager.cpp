#include "file_manager.hpp"
#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>
#include <stdexcept>
#include <system_error>

namespace fs = std::filesystem;
using namespace common;

class FileManagerTest : public ::testing::Test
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

TEST_F(FileManagerTest, readFile_ValidFile_ReturnsExactContent)
{
    std::string const expected = "#include \"dag.hpp\"\n"
                                 "int main() { return 0; }\n";
    fs::path const file = writeTempFile("main.cpp", expected);

    EXPECT_EQ(FileManager::readFile(file), expected);
}

TEST_F(FileManagerTest, readFile_EmptyFile_ReturnsEmptyString)
{
    fs::path const file = writeTempFile("empty.hpp", "");

    EXPECT_TRUE(FileManager::readFile(file).empty());
}

TEST_F(FileManagerTest, readFile_BinaryAndCrlfBytes_AreNotAltered)
{
    std::string const expected("line1\r\nline2\0with_null\r\n", 24);
    fs::path const file = writeTempFile("raw.bin", expected);

    EXPECT_EQ(FileManager::readFile(file), expected);
}

TEST_F(FileManagerTest, readFile_NonExistentFile_ThrowsRuntimeError)
{
    fs::path const missing = temp_dir_ / "does_not_exist.cpp";

    EXPECT_THROW((void)FileManager::readFile(missing), std::runtime_error);
}

TEST_F(FileManagerTest, readFile_DirectoryPath_ThrowsError)
{
    EXPECT_THROW((void)FileManager::readFile(temp_dir_), std::runtime_error);
}

TEST_F(FileManagerTest, openOutputFileStream_EmptyFile_DataGetsWritten)
{
    auto const file = writeTempFile("valid_file.txt", "");
    std::string const expected = "test";

    auto stream = FileManager::openOutputFileStream(file);

    EXPECT_TRUE(stream.is_open());

    stream << expected;
    stream.flush();

    EXPECT_EQ(FileManager::readFile(file), expected);
}

TEST_F(FileManagerTest, openOutputFileStream_NonExistentFile_FileGetsCreated)
{
    fs::path file_path = temp_dir_ / "nonexistent_file.txt";
    std::string const expected = "test";

    auto stream = FileManager::openOutputFileStream(file_path);

    EXPECT_TRUE(stream.is_open());

    stream << expected;
    stream.flush();

    EXPECT_EQ(FileManager::readFile(file_path), expected);
}

TEST_F(FileManagerTest, openOutputFileStream_NonExistentDirectoryWithCreateDirectoriesTrue_FileGetsCreated)
{
    fs::path file_path = temp_dir_ / "nonexistent_dir/file.txt";
    std::string const expected = "test";

    auto stream = FileManager::openOutputFileStream(file_path, true);

    EXPECT_TRUE(stream.is_open());

    stream << expected;
    stream.flush();

    EXPECT_EQ(FileManager::readFile(file_path), expected);
}

TEST_F(FileManagerTest, openOutputFileStream_NonExistentDirectoryWithCreateDirectoriesFalse_ThrowsError)
{
    fs::path file_path = temp_dir_ / "nonexistent_dir/file.txt";
    std::string const expected = "test";

    EXPECT_THROW((void)FileManager::openOutputFileStream(file_path, false), std::runtime_error);
}

TEST_F(FileManagerTest, openOutputFileStream_FileWithData_FileGetsOverwritten)
{
    auto const file = writeTempFile("file_with_data.txt", "data data data");
    std::string const expected = "test";

    auto stream = FileManager::openOutputFileStream(file);

    EXPECT_TRUE(stream.is_open());

    stream << expected;
    stream.flush();

    EXPECT_EQ(FileManager::readFile(file), expected);
}

TEST_F(FileManagerTest, openOutputFileStream_InvalidPermissions_ThrowsRuntimeError)
{
    auto const file = writeTempFile("valid_file.txt", "");

    fs::permissions(file, fs::perms::owner_write | fs::perms::group_write | fs::perms::others_write,
                    fs::perm_options::remove);

    EXPECT_THROW((void)FileManager::openOutputFileStream(file), std::runtime_error);

    fs::permissions(file, fs::perms::owner_write | fs::perms::group_write | fs::perms::others_write,
                    fs::perm_options::add);
}