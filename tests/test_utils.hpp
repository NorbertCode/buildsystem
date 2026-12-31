#pragma once
#include <algorithm>
#include <string>

inline std::string normalizeSlashes(std::string str)
{
    std::replace(str.begin(), str.end(), '\\', '/');
    return str;
}