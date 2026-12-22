// SPDX-License-Identifier: Apache-2.0
#include <groovespec/evaluate.h>
#include <groovespec/onsets.h>
#include <groovespec/pattern.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <optional>
#include <variant>
#include <vector>

using namespace groovespec;

namespace {

using V = std::vector<std::int64_t>;

Hits lane(const Pattern& hits, const std::optional<Pattern>& accent) {
    const auto r = evaluateLane(hits, accent);
    EXPECT_TRUE(std::holds_alternative<Hits>(r));
    return std::holds_alternative<Hits>(r) ? std::get<Hits>(r) : Hits{Onsets{1, {}}, {}};
}

}  // namespace

TEST(Accent, OnRestAddsNothing) {
    const Pattern hits = Pattern::fixed({0, 4, 8, 12}, 16);
    const Hits all = lane(hits, Pattern::residue(2, {0, 1}));
    EXPECT_EQ(all.onsets, (Onsets{16, {0, 4, 8, 12}}));
    EXPECT_EQ(all.accented, (std::vector<bool>{true, true, true, true}));
    const Hits none = lane(hits, Pattern::residue(16, {2}));
    EXPECT_EQ(none.onsets, (Onsets{16, {0, 4, 8, 12}}));
    EXPECT_EQ(none.accented, (std::vector<bool>{false, false, false, false}));
}

TEST(Accent, PeriodMayDiffer) {
    const Hits h = lane(Pattern::euclid(4, 8), Pattern::residue(3, {0}));
    EXPECT_EQ(h.onsets.period, 24);
    EXPECT_EQ(h.onsets.pulses.size(), 12u);
    for (std::size_t i = 0; i < h.onsets.pulses.size(); ++i) {
        EXPECT_EQ(h.onsets.pulses[i], static_cast<std::int64_t>(2 * i));
        const std::int64_t p = h.onsets.pulses[i];
        EXPECT_EQ(h.accented[i], p == 0 || p == 6 || p == 12 || p == 18) << p;
    }
}

TEST(Accent, AbsentMeansNone) {
    const Hits h = lane(Pattern::euclid(3, 8), std::nullopt);
    EXPECT_EQ(h.onsets, (Onsets{8, {0, 3, 6}}));
    EXPECT_EQ(h.accented, (std::vector<bool>{false, false, false}));
}

TEST(Accent, ErrorsPassThrough) {
    const auto bad = evaluateLane(Pattern::euclid(4, 8), Pattern::euclid(9, 8));
    ASSERT_TRUE(std::holds_alternative<Error>(bad));
    EXPECT_EQ(std::get<Error>(bad).kind, Error::Kind::InvalidArgument);

    const auto badHits = evaluateLane(Pattern::euclid(9, 8), std::nullopt);
    ASSERT_TRUE(std::holds_alternative<Error>(badHits));
    EXPECT_EQ(std::get<Error>(badHits).kind, Error::Kind::InvalidArgument);

    Limits limits;
    limits.maxPeriod = 20;
    const auto big = evaluateLane(Pattern::euclid(4, 8), Pattern::residue(3, {0}), {}, limits);
    ASSERT_TRUE(std::holds_alternative<Error>(big));
    const Error& e = std::get<Error>(big);
    EXPECT_EQ(e.kind, Error::Kind::PeriodTooLong);
    EXPECT_EQ(e.needs, 24);
    EXPECT_EQ(e.limit, 20);
}
