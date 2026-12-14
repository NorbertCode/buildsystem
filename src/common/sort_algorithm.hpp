#pragma once
#include <cstdint>

/**
 * @brief Type of topological sorting algorithm - e. g. Kahn's topological sort
 *
 * Implemented as a way to add new algorithms without modyfing unnecessary code.
 */
enum class SortAlgorithm : std::uint8_t
{
    Kahn
    // Can add more if needed.
};