// SPDX-License-Identifier: Apache-2.0
//
// Which numbers of a range a pattern contains, found from its parts and never from its period
// (design §3.9). Internal: no public header includes it.
#pragma once

#include <groovespec/evaluate.h>
#include <groovespec/pattern.h>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace groovespec::detail {

struct Asking {
    const PatternTable& table;
    const Limits& limits;
    // A number for each name that is greater than those of all the names it refers to.
    std::function<std::size_t(const std::string&)> place;
    // Counts work, or returns the Error of having none left.
    std::function<std::optional<Error>(std::int64_t)> spend;
};

// The numbers from `low` to `high`, both included, that `pattern` contains, in order. Its
// arguments, and those of every name it reaches, must have been checked. Names are resolved
// without recursion.
Result<std::vector<std::int64_t>> numbersWithin(const Pattern& pattern, std::int64_t low, std::int64_t high,
                                                const Asking& asking);

}  // namespace groovespec::detail
