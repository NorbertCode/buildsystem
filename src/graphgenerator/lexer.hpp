#pragma once
#include <cstddef>
#include <filesystem>
#include <optional>
#include <string_view>
#include <vector>

namespace graphgenerator
{

class SourceCursor
{
  public:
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

[[nodiscard]] std::string readFile(std::filesystem::path const& file_path);
[[nodiscard]] std::vector<std::filesystem::path> scanIncludes(std::string_view source);
} // namespace graphgenerator