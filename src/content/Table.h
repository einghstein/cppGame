#pragma once
#include <algorithm>
#include <iterator>

// True if a table describes every value of an enum exactly once. Blocks, items and sounds check
// this while compiling, so nothing can be forgotten.
template <class Id, class Entry, std::size_t Size>
constexpr bool describesEvery(const Entry (&table)[Size])
{
    for (int id = 0; id < int(Id::Count); ++id)
        if (std::count_if(std::begin(table), std::end(table), [&](const Entry& entry) { return entry.id == Id(id); }) != 1)
            return false;
    return true;
}
