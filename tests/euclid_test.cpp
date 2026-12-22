// SPDX-License-Identifier: Apache-2.0
#include <groovespec/evaluate.h>
#include <groovespec/pattern.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <variant>
#include <vector>

#include "fixture_lines.h"

using namespace groovespec;

TEST(Euclid, MatchesTableTo64) {
    const auto lines = fixture::recordLines("euclid.json", "k");
    ASSERT_EQ(lines.size(), 2080u);
    for (const auto& line : lines) {
        const auto v = fixture::integers(line);
        ASSERT_GE(v.size(), 2u) << line;
        const std::int64_t k = v[0];
        const std::int64_t n = v[1];
        const std::vector<std::int64_t> onsets(v.begin() + 2, v.end());
        const auto result = evaluate(Pattern::euclid(k, n));
        ASSERT_TRUE(std::holds_alternative<Onsets>(result)) << line;
        const Onsets expected{n, onsets};
        EXPECT_EQ(std::get<Onsets>(result), expected) << "euclid(" << k << ", " << n << ")";
    }
}

TEST(Euclid, ZeroIsSilent) {
    const auto result = evaluate(Pattern::euclid(0, 16));
    ASSERT_TRUE(std::holds_alternative<Onsets>(result));
    EXPECT_EQ(std::get<Onsets>(result), (Onsets{16, {}}));
}
