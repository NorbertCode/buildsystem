#include "lexer.hpp"
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <ios>
#include <optional>
#include <string_view>
#include <vector>

namespace graphgenerator
{
bool SourceCursor::isAtEnd() const
{
    return pos_ >= source_.size();
}

char SourceCursor::checkOneChar(std::size_t offset) const
{
    return (pos_ + offset < source_.size()) ? source_[pos_ + offset] : '\0';
}

char SourceCursor::advance()
{
    return source_[pos_++];
}

bool SourceCursor::trySkipCommentOrString()
{
    if (checkOneChar() == '/' && checkOneChar(1) == '/')
    {
        skipLineComment();
        return true;
    }
    if (checkOneChar() == '/' && checkOneChar(1) == '*')
    {
        skipBlockComment();
        return true;
    }
    if (checkOneChar() == '"')
    {
        skipStringLiteral();
        return true;
    }
    return false;
}

std::optional<std::filesystem::path> SourceCursor::parseQuotedInclude()
{
    skipHorizontalWhitespace();
    if (!matchcKeyword("include"))
    {
        return std::nullopt;
    }

    skipHorizontalWhitespace();
    if (checkOneChar() != '"')
    {
        return std::nullopt;
    }

    advance(); // Move past first '""
    std::size_t const start = pos_;
    while (!isAtEnd() && checkOneChar() != '"' && checkOneChar() != '\n')
    {
        advance();
    }

    if (checkOneChar() != '"')
    {
        return std::nullopt;
    }

    std::string_view const raw_path = source_.substr(start, pos_ - start);
    advance(); // Move past last '""
    return std::filesystem::path(raw_path);
}

bool SourceCursor::matchcKeyword(std::string_view keyword)
{
    if (source_.substr(pos_, keyword.size()) != keyword)
    {
        return false;
    }
    pos_ += keyword.size();
    return true;
}

void SourceCursor::skipLineComment()
{
    while (!isAtEnd() && checkOneChar() != '\n')
    {
        advance();
    }
}

void SourceCursor::skipBlockComment()
{
    advance(); // Move to first '*'
    while (!isAtEnd())
    {
        if (checkOneChar() == '*' && checkOneChar(1) == '/')
        {
            advance();
            advance();
            return;
        }
        advance();
    }
}

void SourceCursor::skipStringLiteral()
{
    advance(); // Move after opening '"'
    while (!isAtEnd())
    {
        char const character = advance();
        if (character == '\\' && !isAtEnd())
        {
            advance();
        }
        else if (character == '"')
        {
            return;
        }
    }
}

void SourceCursor::skipHorizontalWhitespace()
{
    while (!isAtEnd() && (checkOneChar() == ' ' || checkOneChar() == '\t'))
    {
        advance();
    }
}

std::string readFile(const std::filesystem::path& file_path)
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

std::vector<std::filesystem::path> scanIncludes(std::string_view source)
{
    SourceCursor cursor(source);
    std::vector<std::filesystem::path> includes;
    bool at_line_start = true;

    while (!cursor.isAtEnd())
    {
        char const symbol = cursor.checkOneChar();

        if (symbol == '\n')
        {
            cursor.advance();
            at_line_start = true;
            continue;
        }

        if (symbol == ' ' || symbol == '\t' || symbol == '\r')
        {
            cursor.advance();
            continue;
        }

        if (cursor.trySkipCommentOrString())
        {
            at_line_start = false;
            continue;
        }

        if (symbol == '#' && at_line_start)
        {
            cursor.advance(); // Move past '#'
            if (auto path = cursor.parseQuotedInclude())
            {
                includes.push_back(std::move(*path));
            }
            at_line_start = false;
            continue;
        }

        cursor.advance();
        at_line_start = false;
    }

    return includes;
}

} // namespace graphgenerator