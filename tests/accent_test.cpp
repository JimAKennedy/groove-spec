// SPDX-License-Identifier: Apache-2.0
#include <groovespec/evaluate.h>
#include <groovespec/onsets.h>
#include <groovespec/pattern.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <optional>
#include <random>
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
    EXPECT_EQ(all.levels, (std::vector<std::int32_t>{1, 1, 1, 1}));
    const Hits none = lane(hits, Pattern::residue(16, {2}));
    EXPECT_EQ(none.onsets, (Onsets{16, {0, 4, 8, 12}}));
    EXPECT_EQ(none.levels, (std::vector<std::int32_t>{0, 0, 0, 0}));
}

TEST(Accent, PeriodMayDiffer) {
    const Hits h = lane(Pattern::euclid(4, 8), Pattern::residue(3, {0}));
    EXPECT_EQ(h.onsets.period, 24);
    EXPECT_EQ(h.onsets.pulses.size(), 12u);
    for (std::size_t i = 0; i < h.onsets.pulses.size(); ++i) {
        EXPECT_EQ(h.onsets.pulses[i], static_cast<std::int64_t>(2 * i));
        const std::int64_t p = h.onsets.pulses[i];
        EXPECT_EQ(h.levels[i], p % 6 == 0 ? 1 : 0) << p;
    }
}

TEST(Accent, AbsentMeansNone) {
    const Hits h = lane(Pattern::euclid(3, 8), std::nullopt);
    EXPECT_EQ(h.onsets, (Onsets{8, {0, 3, 6}}));
    EXPECT_EQ(h.levels, (std::vector<std::int32_t>{0, 0, 0}));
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

TEST(ReduceHits, HitsAndAccentsTogether) {
    const Pattern even = Pattern::residue(2, {0});
    // An accent of period 70 that no hit meets.
    EXPECT_EQ(reduce(lane(even, Pattern::fixed({1}, 70))).onsets, (Onsets{2, {0}}));
    // Every third hit accented.
    const Hits third = reduce(lane(even, Pattern::residue(12, {0, 6})));
    EXPECT_EQ(third.onsets, (Onsets{6, {0, 2, 4}}));
    EXPECT_EQ(third.levels, (std::vector<std::int32_t>{1, 0, 0}));
    // The accented hits repeat sooner than the hits.
    EXPECT_EQ(reduce(lane(Pattern::fixed({0, 1, 4}, 8), Pattern::residue(4, {0}))).onsets.period, 8);
    // No hits at all.
    const Hits silent = reduce(lane(Pattern::fixed({}, 16), Pattern::euclid(3, 8)));
    EXPECT_EQ(silent.onsets, (Onsets{1, {}}));
    EXPECT_TRUE(silent.levels.empty());
}

TEST(ReduceHits, AgreesWithTryingEveryPeriod) {
    std::mt19937 rng(1);
    for (int round = 0; round < 3000; ++round) {
        // A random cell of 0 rest, 1 hit, 2 and 3 accented hits, repeated.
        const std::size_t cell = 1 + rng() % 12, times = 1 + rng() % 12;
        std::vector<unsigned> at(cell);
        for (unsigned& a : at) a = rng() % 4;
        const std::size_t period = cell * times;
        Hits h{Onsets{static_cast<std::int64_t>(period), {}}, {}};
        for (std::size_t i = 0; i < period; ++i) {
            if (at[i % cell] == 0) continue;
            h.onsets.pulses.push_back(static_cast<std::int64_t>(i));
            h.levels.push_back(static_cast<std::int32_t>(at[i % cell]) - 1);
        }
        std::size_t shortest = 1;
        for (; shortest < period; ++shortest) {
            bool same = period % shortest == 0;
            for (std::size_t i = 0; same && i < period; ++i) {
                same = at[i % cell] == at[(i + shortest) % period % cell];
            }
            if (same) break;
        }
        const Hits r = reduce(h);
        ASSERT_EQ(r.onsets.period, static_cast<std::int64_t>(shortest));
        std::size_t next = 0;
        for (std::size_t i = 0; i < shortest; ++i) {
            if (at[i % cell] == 0) continue;
            ASSERT_LT(next, r.onsets.pulses.size());
            ASSERT_EQ(r.onsets.pulses[next], static_cast<std::int64_t>(i));
            ASSERT_EQ(r.levels[next], static_cast<std::int32_t>(at[i % cell]) - 1);
            ++next;
        }
        ASSERT_EQ(next, r.onsets.pulses.size());
    }
}

TEST(ReduceHits, LevelsMustRepeat) {
    const Hits twoLevels{Onsets{4, {0, 2}}, {1, 2}};
    EXPECT_EQ(reduce(twoLevels).onsets.period, 4);
    EXPECT_EQ(reduce(twoLevels).levels, (std::vector<std::int32_t>{1, 2}));
    EXPECT_EQ(reduce(Hits{Onsets{4, {0, 2}}, {2, 2}}).onsets.period, 2);
}

TEST(Accent, FirstPatternThatHoldsTheHit) {
    const PatternTable none;
    Evaluator evaluator(none);
    const Hits h = std::get<Hits>(evaluator.lane(
        Onsets{8, {0, 2, 4, 6}}, {Onsets{8, {4}}, Onsets{4, {0}}, Onsets{8, {1, 2, 4}}}));
    EXPECT_EQ(h.onsets.period, 8);
    EXPECT_EQ(h.levels, (std::vector<std::int32_t>{2, 3, 1, 0}));
}
