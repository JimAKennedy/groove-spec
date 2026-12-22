// SPDX-License-Identifier: Apache-2.0
#include <groovespec/onsets.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

using groovespec::Onsets;
using groovespec::reduce;
using groovespec::sameRhythm;
using Ints = std::vector<std::int64_t>;

TEST(Onsets, ReducesToShortestPeriod) {
    EXPECT_EQ(reduce(Onsets{4, Ints{0, 2}}), (Onsets{2, Ints{0}}));
    EXPECT_EQ(reduce(Onsets{12, Ints{0, 3, 6, 9}}), (Onsets{3, Ints{0}}));
    EXPECT_EQ(reduce(Onsets{8, Ints{0, 3}}), (Onsets{8, Ints{0, 3}}));
}

TEST(Onsets, SilenceReducesToPeriodOne) {
    EXPECT_EQ(reduce(Onsets{16, Ints{}}), (Onsets{1, Ints{}}));
}

TEST(Onsets, FullReducesToPeriodOne) {
    EXPECT_EQ(reduce(Onsets{5, Ints{0, 1, 2, 3, 4}}), (Onsets{1, Ints{0}}));
}

TEST(Onsets, SameRhythmComparesReducedForms) {
    EXPECT_TRUE(sameRhythm(Onsets{4, Ints{0, 2}}, Onsets{6, Ints{0, 2, 4}}));
    EXPECT_FALSE(sameRhythm(Onsets{4, Ints{0, 2}}, Onsets{4, Ints{1, 3}}));
}
