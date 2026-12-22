// SPDX-License-Identifier: Apache-2.0
#include <groovespec/evaluate.h>
#include <groovespec/onsets.h>
#include <groovespec/pattern.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <variant>
#include <vector>

using namespace groovespec;

namespace {

using V = std::vector<std::int64_t>;

Onsets expectOnsets(const Pattern& p) {
    const auto result = evaluate(p);
    EXPECT_TRUE(std::holds_alternative<Onsets>(result));
    return std::holds_alternative<Onsets>(result) ? std::get<Onsets>(result) : Onsets{0, {}};
}

void expectInvalid(const Pattern& p) {
    const auto result = evaluate(p);
    ASSERT_TRUE(std::holds_alternative<Error>(result));
    EXPECT_EQ(std::get<Error>(result).kind, Error::Kind::InvalidArgument);
}

}  // namespace

TEST(Evaluate, Euclid) {
    EXPECT_EQ(expectOnsets(Pattern::euclid(5, 8)), (Onsets{8, {0, 2, 3, 5, 6}}));
}

TEST(Evaluate, Residue) {
    EXPECT_EQ(expectOnsets(Pattern::residue(8, {3, 0})), (Onsets{8, {0, 3}}));
}

TEST(Evaluate, Cells) {
    EXPECT_EQ(expectOnsets(Pattern::cells({2, 2, 3})), (Onsets{7, {0, 2, 4}}));
}

TEST(Evaluate, Fixed) {
    EXPECT_EQ(expectOnsets(Pattern::fixed({0, 3, 6, 10, 12}, 16)),
              (Onsets{16, {0, 3, 6, 10, 12}}));
    EXPECT_EQ(expectOnsets(Pattern::fixed({}, 16)), (Onsets{16, {}}));
}

TEST(Invalid, ResidueRemainderOutOfRange) {
    expectInvalid(Pattern::residue(8, {9}));
    expectInvalid(Pattern::residue(8, {8}));
    expectInvalid(Pattern::residue(8, {-1}));
}

TEST(Invalid, EuclidMoreHitsThanSteps) {
    expectInvalid(Pattern::euclid(5, 4));
}

TEST(Invalid, EmptyResidue) {
    expectInvalid(Pattern::residue(8, {}));
}

TEST(Invalid, EmptyCells) {
    expectInvalid(Pattern::cells({}));
}

TEST(Invalid, FixedRepeatedOnset) {
    expectInvalid(Pattern::fixed({3, 3}, 16));
}

TEST(Invalid, FixedOnsetPastSteps) {
    expectInvalid(Pattern::fixed({16}, 16));
    expectInvalid(Pattern::fixed({-1}, 16));
}

TEST(Invalid, NonPositivePeriod) {
    for (const std::int64_t bad : {0, -1}) {
        expectInvalid(Pattern::euclid(0, bad));
        expectInvalid(Pattern::residue(bad, {0}));
        expectInvalid(Pattern::fixed({}, bad));
        expectInvalid(Pattern::cells({2, bad}));
    }
}

TEST(Invalid, NegativeEuclidHits) {
    expectInvalid(Pattern::euclid(-1, 8));
}

TEST(Invalid, OperatorsNotYetEvaluated) {
    expectInvalid(Pattern::complement(Pattern::euclid(1, 4)));
}

TEST(Equality, IgnoresWrittenPeriod) {
    const Onsets a = expectOnsets(Pattern::euclid(2, 4));
    const Onsets b = expectOnsets(Pattern::residue(2, {0}));
    EXPECT_NE(a, b);
    EXPECT_TRUE(sameRhythm(a, b));
}

TEST(Limit, LeafPeriodNamesLimit) {
    const auto result = evaluate(Pattern::euclid(1, 9), {}, Limits{8});
    ASSERT_TRUE(std::holds_alternative<Error>(result));
    const Error& e = std::get<Error>(result);
    EXPECT_EQ(e.kind, Error::Kind::PeriodTooLong);
    EXPECT_EQ(e.needs, 9);
    EXPECT_EQ(e.limit, 8);
}

TEST(Limit, CellsSumCannotOverflow) {
    const std::int64_t big = INT64_MAX / 2 + 1;
    const auto result = evaluate(Pattern::cells({big, big}));
    ASSERT_TRUE(std::holds_alternative<Error>(result));
    EXPECT_EQ(std::get<Error>(result).kind, Error::Kind::PeriodTooLong);
}
