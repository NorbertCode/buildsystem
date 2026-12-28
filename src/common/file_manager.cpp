#include "file_manager.hpp"
#include <fstream>

namespace common
{
std::string FileManager::readFile(std::filesystem::path const& file_path)
{
    if (!std::filesystem::is_regular_file(file_path))
    {
        throw std::runtime_error("Not a regular file: " + file_path.string());
    }

    std::ifstream file(file_path, std::ios::binary | std::ios::ate);

    if (!file)
    {
        throw std::runtime_error("Failed to open file: " + file_path.string());
    }

    auto const size = file.tellg();
    if (size <= 0)
    {
        return {};
    }

    std::string content(static_cast<std::size_t>(size), '\0');

    file.seekg(0, std::ios::beg);
    file.read(content.data(), size);

    return content;
}

std::ofstream FileManager::openOutputFileStream(const std::filesystem::path& file_path)
{
    if (!std::filesystem::is_regular_file(file_path))
    {
        throw std::runtime_error("Not a regular file: " + file_path.string());
    }

    std::ofstream file(file_path, std::ios::binary | std::ios::ate);

    if (!file)
    {
        throw std::runtime_error("Failed to open file: " + file_path.string());
    }

    return file;
}
} // namespace common