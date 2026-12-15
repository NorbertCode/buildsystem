#include "bubble_sort.hpp"
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

std::vector<std::size_t> sortBubble(std::vector<std::size_t>& array)
{
    std::uint32_t outer = 0;
    std::uint32_t inner = 0;

    for (outer = 0; outer < array.size(); ++outer)
    {
        for (inner = 0; inner < array.size() - outer - 1; ++inner)
        {
            if (array[inner] > array[inner + 1])
            {
                std::swap(array[inner], array[inner + 1]);
            }
        }
    };

    return array;
}