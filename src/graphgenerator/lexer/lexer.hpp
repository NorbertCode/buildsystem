#pragma once
#include <cstddef>
#include <filesystem>
#include <optional>
#include <string_view>
#include <vector>

namespace graphgenerator
{

/**
 * @brief Helper class that represents a cursor in read string text.
 *
 * It concentrates on detecting unquoted includes and parsing them, while skipping the rest of the string content.
 *
 */
class SourceCursor
{
  public:
    /**
     * @brief Explicit constructor of the cursor - disallows unintented implicit conversions.
     *
     * @param source Content of the file that is being scanned.
     *
     */
    explicit SourceCursor(std::string_view source) : source_(source) {};

    [[nodiscard]] bool isAtEnd() const;
    [[nodiscard]] char checkOneChar(std::size_t offset = 0) const;
    char advance();
    [[nodiscard]] bool trySkipCommentOrString();
    std::optional<std::filesystem::path> parseQuotedInclude();

  private:
    [[nodiscard]] bool matchcKeyword(std::string_view keyword);
    void skipLineComment();
    void skipBlockComment();
    void skipHorizontalWhitespace();
    void skipStringLiteral();

    std::string_view source_;
    size_t pos_ = 0;
};

/**
 * @brief This function copies content of the given file as a binary
 *        data and converts it to string in order to not be limited by given OS string format.
 * @param file_path Path to file which content we want to copy.
 * @return One string of file's content without any altercations.
 */
[[nodiscard]] std::string readFile(std::filesystem::path const& file_path);

/**
 * @brief This function scans for unquoted includes in given string source.
 *
 * @param source String content of the file passed as std::string_view
 * @return Vector of file paths to detected includes in the content.
 */
[[nodiscard]] std::vector<std::filesystem::path> scanIncludes(std::string_view source);
} // namespace graphgenerator