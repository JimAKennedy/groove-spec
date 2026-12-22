// SPDX-License-Identifier: Apache-2.0
#include <groovespec/evaluate.h>
#include <groovespec/pattern.h>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <sstream>
#include <string>
#include <variant>
#include <vector>

#include "fixture_lines.h"

using namespace groovespec;

namespace {

// Builds a pattern from postfix: `R m c r1 .. rc`, `I c`, `U c`, `C`.
bool fromRpn(const std::string& rpn, Pattern& out) {
    std::istringstream in(rpn);
    std::vector<Pattern> stack;
    const auto pop = [&](std::int64_t count, std::vector<Pattern>& parts) {
        if (count < 1 || static_cast<std::size_t>(count) > stack.size()) {
            return false;
        }
        parts.assign(stack.end() - count, stack.end());
        stack.erase(stack.end() - count, stack.end());
        return true;
    };
    std::string word;
    while (in >> word) {
        if (word == "R") {
            std::int64_t m = 0;
            std::int64_t c = 0;
            in >> m >> c;
            std::vector<std::int64_t> rs(static_cast<std::size_t>(c));
            for (auto& r : rs) {
                in >> r;
            }
            stack.push_back(Pattern::residue(m, rs));
        } else if (word == "I" || word == "U") {
            std::int64_t c = 0;
            in >> c;
            std::vector<Pattern> parts;
            if (!pop(c, parts)) {
                return false;
            }
            stack.push_back(word == "I" ? Pattern::intersect(parts) : Pattern::unite(parts));
        } else if (word == "C") {
            std::vector<Pattern> parts;
            if (!pop(1, parts)) {
                return false;
            }
            stack.push_back(Pattern::complement(parts[0]));
        } else {
            return false;
        }
    }
    if (stack.size() != 1) {
        return false;
    }
    out = stack[0];
    return true;
}

}  // namespace

TEST(Sieves, MatchMusic21) {
    const auto lines = fixture::recordLines("sieves.json", "rpn");
    ASSERT_EQ(lines.size(), 500u);
    for (const std::string& line : lines) {
        const std::string rpn = fixture::stringField(line, "rpn");
        // Integers after the rpn string: the period, then the onsets.
        const std::vector<std::int64_t> nums = fixture::integers(line);
        ASSERT_FALSE(nums.empty()) << line;
        Pattern p = Pattern::euclid(0, 1);
        ASSERT_TRUE(fromRpn(rpn, p)) << rpn;
        const auto result = evaluate(p);
        ASSERT_TRUE(std::holds_alternative<Onsets>(result)) << rpn;
        const Onsets& got = std::get<Onsets>(result);
        EXPECT_EQ(got.period, nums[0]) << rpn;
        EXPECT_EQ(got.pulses, std::vector<std::int64_t>(nums.begin() + 1, nums.end())) << rpn;
    }
}
