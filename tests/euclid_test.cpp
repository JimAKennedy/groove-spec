// SPDX-License-Identifier: Apache-2.0
#include <groovespec/evaluate.h>
#include <groovespec/pattern.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <utility>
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

namespace {

std::vector<std::int64_t> gaps(const std::vector<std::int64_t>& onsets, std::int64_t n) {
    std::vector<std::int64_t> g;
    for (std::size_t i = 0; i < onsets.size(); ++i) {
        const std::int64_t next = i + 1 < onsets.size() ? onsets[i + 1] : onsets[0] + n;
        g.push_back(next - onsets[i]);
    }
    return g;
}

// True when `a` is a rotation of `b` (KMP search of a in b+b).
bool isRotation(const std::vector<std::int64_t>& a, const std::vector<std::int64_t>& b) {
    if (a.size() != b.size()) {
        return false;
    }
    std::vector<std::size_t> fail(a.size() + 1, 0);
    for (std::size_t i = 1, j = 0; i < a.size(); ++i) {
        while (j > 0 && a[i] != a[j]) {
            j = fail[j];
        }
        if (a[i] == a[j]) {
            ++j;
        }
        fail[i + 1] = j;
    }
    std::size_t j = 0;
    for (std::size_t i = 0; i < 2 * b.size(); ++i) {
        const std::int64_t c = b[i % b.size()];
        while (j > 0 && (j == a.size() || c != a[j])) {
            j = fail[j];
        }
        if (c == a[j]) {
            ++j;
        }
        if (j == a.size()) {
            return true;
        }
    }
    return false;
}

}  // namespace

TEST(Euclid, LargePairsAreFast) {
    const auto single = evaluate(Pattern::euclid(1, 65536));
    ASSERT_TRUE(std::holds_alternative<Onsets>(single));
    EXPECT_EQ(std::get<Onsets>(single), (Onsets{65536, {0}}));

    const std::vector<std::pair<std::int64_t, std::int64_t>> pairs = {
        {2, 65536}, {65535, 65536}, {12345, 65536}, {40000, 65521}, {3, 65535}, {65534, 65536}};
    for (const auto& [k, n] : pairs) {
        const auto result = evaluate(Pattern::euclid(k, n));
        ASSERT_TRUE(std::holds_alternative<Onsets>(result)) << k << "," << n;
        const Onsets& o = std::get<Onsets>(result);
        EXPECT_EQ(o.period, n);
        ASSERT_EQ(static_cast<std::int64_t>(o.pulses.size()), k) << k << "," << n;
        EXPECT_EQ(o.pulses.front(), 0);
        std::vector<std::int64_t> down;
        for (std::int64_t i = 0; i < k; ++i) {
            down.push_back(i * n / k);
        }
        EXPECT_TRUE(isRotation(gaps(o.pulses, n), gaps(down, n))) << k << "," << n;
    }
}
