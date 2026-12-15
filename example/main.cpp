#include "bubble_sort.hpp"
#include <cstddef>
#include <cstdio>
#include <iostream>
#include <vector>

void print_array(std::vector<std::size_t> const& array)
{
    for (auto element : array)
    {
        std::cout << element << ' ';
    }
}

int main()
{
    std::vector<std::size_t> array_to_sort{4, 3, 1, 2};

    std::cout << "Unsorted array: ";
    print_array(array_to_sort);
    std::cout << '\n';

    std::cout << "Sorted array: ";
    print_array(sortBubble(array_to_sort));
    std::cout << '\n';

    return 0;
}