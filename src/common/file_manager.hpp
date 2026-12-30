#pragma once
#include <filesystem>
#include <fstream>
#include <string>

namespace common
{
/**
 * @brief Utility class which handles files.
 */
class FileManager
{
  public:
    /**
     * @brief This function copies content of the given file as a binary
     *        data and converts it to string in order to not be limited by given OS string format.
     * @param file_path Path to file which content we want to copy.
     * @return One string of file's content without any altercations.
     */
    [[nodiscard]] static std::string readFile(std::filesystem::path const& file_path);

    /**
     * @brief Opens and returns a file as a stream ready to write into.
     * @param file_path Path to file which content we want to copy.
     * @param create_directories Whether to create parent directories if they don't exist.
     * @return Ouput stream to the given file.
     * @warning The file is cleared upon opening. The contents will be erased when calling this method.
     */
    [[nodiscard]] static std::ofstream openOutputFileStream(std::filesystem::path const& file_path,
                                                            bool create_directories = true);
};
} // namespace common