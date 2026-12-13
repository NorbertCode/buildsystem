#include "lexer.hpp"
#include <cstddef>
#include <filesystem>
#include <optional>
#include <string_view>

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
    advance(); // Move past '#'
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

} // namespace graphgenerator