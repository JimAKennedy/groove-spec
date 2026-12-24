// SPDX-License-Identifier: Apache-2.0
#include <groovespec/evaluate.h>
#include <groovespec/onsets.h>
#include <groovespec/pattern.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <string>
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

TEST(Invalid, ResidueRepeatedRemainder) {
    expectInvalid(Pattern::residue(8, {1, 1, 3}));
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

TEST(Invalid, EmptyUnion) {
    expectInvalid(Pattern::unite({}));
}

TEST(Invalid, EmptyIntersect) {
    expectInvalid(Pattern::intersect({}));
}

TEST(Evaluate, Union) {
    EXPECT_EQ(expectOnsets(Pattern::unite({Pattern::residue(4, {0}), Pattern::residue(6, {0})})),
              (Onsets{12, {0, 4, 6, 8}}));
}

TEST(Evaluate, Intersect) {
    EXPECT_EQ(
        expectOnsets(Pattern::intersect({Pattern::residue(4, {0}), Pattern::residue(6, {0})})),
        (Onsets{12, {0}}));
}

TEST(Evaluate, Complement) {
    EXPECT_EQ(expectOnsets(Pattern::complement(Pattern::euclid(3, 8))),
              (Onsets{8, {1, 2, 4, 5, 7}}));
}

TEST(Evaluate, Rotate) {
    const Pattern base = Pattern::fixed({0, 1}, 8);
    EXPECT_EQ(expectOnsets(Pattern::rotate(base, 3)), (Onsets{8, {3, 4}}));
    EXPECT_EQ(expectOnsets(Pattern::rotate(base, -1)), (Onsets{8, {0, 7}}));
    EXPECT_EQ(expectOnsets(Pattern::rotate(base, 19)), expectOnsets(Pattern::rotate(base, 3)));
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

TEST(Limit, CellsSumBeyond64BitsIsZero) {
    const auto result = evaluate(Pattern::cells({INT64_MAX - 1, 2}), {}, Limits{INT64_MAX, INT64_MAX});
    ASSERT_TRUE(std::holds_alternative<Error>(result));
    const Error& e = std::get<Error>(result);
    EXPECT_EQ(e.kind, Error::Kind::PeriodTooLong);
    EXPECT_EQ(e.needs, 0);
}

TEST(Limit, NamesPeriodAndLimit) {
    const auto result = evaluate(
        Pattern::intersect({Pattern::residue(11, {0}), Pattern::residue(7, {0})}), {}, Limits{64});
    ASSERT_TRUE(std::holds_alternative<Error>(result));
    const Error& e = std::get<Error>(result);
    EXPECT_EQ(e.kind, Error::Kind::PeriodTooLong);
    EXPECT_EQ(e.needs, 77);
    EXPECT_EQ(e.limit, 64);
    EXPECT_NE(e.message.find("77"), std::string::npos);
    EXPECT_NE(e.message.find("64"), std::string::npos);
}

TEST(Limit, RefusesBeforeOverflow) {
    const std::int64_t a = std::int64_t{1} << 32;
    const auto result = evaluate(Pattern::unite({Pattern::residue(a, {0}),
                                                 Pattern::residue(a - 1, {0}),
                                                 Pattern::residue(a - 3, {0})}),
                                 {}, Limits{INT64_MAX, INT64_MAX});
    ASSERT_TRUE(std::holds_alternative<Error>(result));
    const Error& e = std::get<Error>(result);
    EXPECT_EQ(e.kind, Error::Kind::PeriodTooLong);
    EXPECT_EQ(e.needs, 0);
}

TEST(Evaluate, RotateHugePeriodCannotOverflow) {
    // A sparse residue allocates one onset however long its period is.
    for (const std::int64_t period : {(std::int64_t{1} << 62) + 1, INT64_MAX}) {
        const Pattern base = Pattern::residue(period, {0, period - 1});
        const auto fwd = evaluate(Pattern::rotate(base, 5), {}, Limits{INT64_MAX, INT64_MAX});
        ASSERT_TRUE(std::holds_alternative<Onsets>(fwd));
        EXPECT_EQ(std::get<Onsets>(fwd), (Onsets{period, {4, 5}}));
        const auto back = evaluate(Pattern::rotate(base, -5), {}, Limits{INT64_MAX, INT64_MAX});
        ASSERT_TRUE(std::holds_alternative<Onsets>(back));
        EXPECT_EQ(std::get<Onsets>(back), (Onsets{period, {period - 6, period - 5}}));
        const auto extreme = evaluate(Pattern::rotate(base, INT64_MIN), {}, Limits{INT64_MAX, INT64_MAX});
        EXPECT_TRUE(std::holds_alternative<Onsets>(extreme));
    }
}

namespace {

Result<Onsets> evalWith(const Pattern& p, const PatternTable& table) {
    return evaluate(p, table);
}

}  // namespace

TEST(Ref, Resolves) {
    PatternTable table;
    table.emplace("sieve", Pattern::residue(3, {0}));
    table.emplace("gap", Pattern::complement(Pattern::ref("sieve")));
    const auto result = evalWith(Pattern::ref("gap"), table);
    ASSERT_TRUE(std::holds_alternative<Onsets>(result));
    EXPECT_EQ(std::get<Onsets>(result), (Onsets{3, {1, 2}}));
}

TEST(Ref, Unknown) {
    const auto result = evalWith(Pattern::ref("nope"), {});
    ASSERT_TRUE(std::holds_alternative<Error>(result));
    EXPECT_EQ(std::get<Error>(result).kind, Error::Kind::UnknownName);
    EXPECT_EQ(std::get<Error>(result).name, "nope");
}

TEST(Ref, Cycle) {
    PatternTable table;
    table.emplace("a", Pattern::ref("b"));
    table.emplace("b", Pattern::ref("a"));
    auto result = evalWith(Pattern::ref("a"), table);
    ASSERT_TRUE(std::holds_alternative<Error>(result));
    EXPECT_EQ(std::get<Error>(result).kind, Error::Kind::CircularName);
    EXPECT_EQ(std::get<Error>(result).name, "a");

    PatternTable self;
    self.emplace("a", Pattern::ref("a"));
    result = evalWith(Pattern::ref("a"), self);
    ASSERT_TRUE(std::holds_alternative<Error>(result));
    EXPECT_EQ(std::get<Error>(result).kind, Error::Kind::CircularName);
    EXPECT_EQ(std::get<Error>(result).name, "a");
}

TEST(Ref, SharedNameIsNotACycle) {
    PatternTable table;
    table.emplace("s", Pattern::residue(3, {0}));
    const auto result =
        evalWith(Pattern::unite({Pattern::ref("s"), Pattern::ref("s")}), table);
    ASSERT_TRUE(std::holds_alternative<Onsets>(result));
    EXPECT_EQ(std::get<Onsets>(result), (Onsets{3, {0}}));
}

TEST(Ref, ErrorInTargetPassesThrough) {
    PatternTable table;
    table.emplace("bad", Pattern::euclid(5, 4));
    const auto viaRef = evalWith(Pattern::ref("bad"), table);
    const auto direct = evaluate(Pattern::euclid(5, 4));
    ASSERT_TRUE(std::holds_alternative<Error>(viaRef));
    ASSERT_TRUE(std::holds_alternative<Error>(direct));
    EXPECT_EQ(std::get<Error>(viaRef).kind, Error::Kind::InvalidArgument);
    EXPECT_EQ(std::get<Error>(viaRef).message, std::get<Error>(direct).message);
}

TEST(Ref, CycleAfterPrefix) {
    PatternTable table;
    table.emplace("x", Pattern::ref("a"));
    table.emplace("a", Pattern::ref("b"));
    table.emplace("b", Pattern::ref("a"));
    const auto result = evalWith(Pattern::ref("x"), table);
    ASSERT_TRUE(std::holds_alternative<Error>(result));
    EXPECT_EQ(std::get<Error>(result).kind, Error::Kind::CircularName);
    EXPECT_EQ(std::get<Error>(result).name, "a");
}

TEST(Ref, CycleThroughOperator) {
    PatternTable table;
    table.emplace("a", Pattern::unite({Pattern::residue(4, {0}), Pattern::ref("b")}));
    table.emplace("b", Pattern::rotate(Pattern::ref("a"), 1));
    const auto result = evalWith(Pattern::ref("a"), table);
    ASSERT_TRUE(std::holds_alternative<Error>(result));
    EXPECT_EQ(std::get<Error>(result).kind, Error::Kind::CircularName);
    EXPECT_EQ(std::get<Error>(result).name, "a");
}

TEST(Ref, SharedChainIsLinear) {
    // a_i = union(a_{i+1}, a_{i+1}): 2^64 paths, 65 names.
    PatternTable table;
    for (int i = 0; i < 64; ++i) {
        const std::string next = "a" + std::to_string(i + 1);
        table.emplace("a" + std::to_string(i), Pattern::unite({Pattern::ref(next), Pattern::ref(next)}));
    }
    table.emplace("a64", Pattern::residue(1, {0}));
    const auto result = evalWith(Pattern::ref("a0"), table);
    ASSERT_TRUE(std::holds_alternative<Onsets>(result));
    EXPECT_EQ(std::get<Onsets>(result), (Onsets{1, {0}}));
}

TEST(Ref, LongChainDoesNotOverflow) {
    constexpr int kNames = 200000;
    PatternTable table;
    for (int i = 0; i < kNames - 1; ++i) {
        table.emplace("a" + std::to_string(i), Pattern::ref("a" + std::to_string(i + 1)));
    }
    table.emplace("a" + std::to_string(kNames - 1), Pattern::euclid(3, 8));
    const auto result = evalWith(Pattern::ref("a0"), table);
    ASSERT_TRUE(std::holds_alternative<Onsets>(result));
    EXPECT_EQ(std::get<Onsets>(result), (Onsets{8, {0, 3, 6}}));
}

TEST(Ref, WideUnionIsLinear) {
    constexpr int kNames = 100000;
    PatternTable table;
    std::vector<Pattern> refs;
    refs.reserve(kNames);
    for (int i = 0; i < kNames; ++i) {
        const std::string name = "n" + std::to_string(i);
        table.emplace(name, Pattern::euclid(3, 8));
        refs.push_back(Pattern::ref(name));
    }
    const auto result = evalWith(Pattern::unite(std::move(refs)), table);
    ASSERT_TRUE(std::holds_alternative<Onsets>(result));
    EXPECT_EQ(std::get<Onsets>(result), (Onsets{8, {0, 3, 6}}));
}

TEST(Ref, ErrorOrderIsLeftToRight) {
    const auto kindOf = [](const Pattern& p) {
        const auto result = evaluate(p);
        EXPECT_TRUE(std::holds_alternative<Error>(result));
        return std::holds_alternative<Error>(result) ? std::get<Error>(result).kind
                                                     : Error::Kind::PeriodTooLong;
    };
    EXPECT_EQ(kindOf(Pattern::unite({Pattern::euclid(5, 4), Pattern::ref("nope")})),
              Error::Kind::InvalidArgument);
    EXPECT_EQ(kindOf(Pattern::unite({Pattern::ref("nope"), Pattern::euclid(5, 4)})),
              Error::Kind::UnknownName);
}

TEST(Ref, ErrorInNameIsReportedAfterEarlierArgumentError) {
    PatternTable table;
    table.emplace("bad", Pattern::euclid(5, 4));
    const auto result =
        evalWith(Pattern::unite({Pattern::euclid(-1, 8), Pattern::ref("bad")}), table);
    ASSERT_TRUE(std::holds_alternative<Error>(result));
    EXPECT_EQ(std::get<Error>(result).message, "euclid: the number of hits cannot be negative");
}

namespace {

// n0 is a pattern of `period` pulses and each later name the complement of the one
// before it, in either written order.
PatternTable chainOf(int names, std::int64_t period) {
    PatternTable table;
    table.emplace("n0", Pattern::euclid(period / 2 + 1, period));
    for (int i = 1; i < names; ++i) {
        table.emplace("n" + std::to_string(i),
                      Pattern::complement(Pattern::ref("n" + std::to_string(i - 1))));
    }
    return table;
}

// The least maxWork with which one Evaluator evaluates every name of the chain.
std::int64_t workFor(int names, std::int64_t period) {
    const PatternTable table = chainOf(names, period);
    const auto enough = [&](std::int64_t maxWork) {
        Evaluator evaluator(table, Limits{65536, maxWork});
        for (int i = 0; i < names; ++i) {
            if (evaluator.evaluateName("n" + std::to_string(i))) {
                return false;
            }
        }
        return true;
    };
    std::int64_t low = 0, high = 1;
    while (!enough(high)) {
        low = high;
        high *= 2;
    }
    while (high - low > 1) {
        const std::int64_t middle = low + (high - low) / 2;
        (enough(middle) ? high : low) = middle;
    }
    return high;
}

}  // namespace

TEST(Work, GrowsInProportionToAChain) {
    // One for n0 and two, the complement and the ref, for each other name.
    EXPECT_EQ(workFor(10, 16), 16 * (1 + 2 * 9));
    EXPECT_EQ(workFor(100, 16), 16 * (1 + 2 * 99));
}

TEST(Work, RefusedPastTheLimit) {
    const Pattern p = Pattern::unite({Pattern::euclid(3, 8), Pattern::euclid(5, 8)});
    // Each of two parts, once evaluated and once combined, and the union itself.
    EXPECT_TRUE(std::holds_alternative<Onsets>(evaluate(p, {}, Limits{65536, 40})));
    const auto r = evaluate(p, {}, Limits{65536, 39});
    ASSERT_TRUE(std::holds_alternative<Error>(r));
    EXPECT_EQ(std::get<Error>(r).kind, Error::Kind::TooMuchWork);
    EXPECT_EQ(std::get<Error>(r).limit, 39);
    EXPECT_EQ(std::get<Error>(r).needs, 0);
}

TEST(Evaluator, StaysUsableAfterAnError) {
    PatternTable table;
    table.emplace("good", Pattern::euclid(3, 8));
    table.emplace("bad", Pattern::unite({Pattern::ref("good"), Pattern::ref("missing")}));
    Evaluator evaluator(table);
    for (int i = 0; i < 2; ++i) {  // the same answer again, not a cycle
        const auto r = evaluator.evaluate(Pattern::ref("bad"));
        ASSERT_TRUE(std::holds_alternative<Error>(r));
        EXPECT_EQ(std::get<Error>(r).kind, Error::Kind::UnknownName);
        EXPECT_EQ(std::get<Error>(r).name, "missing");
    }
    const auto good = evaluator.evaluate(Pattern::complement(Pattern::ref("good")));
    ASSERT_TRUE(std::holds_alternative<Onsets>(good));
    EXPECT_EQ(std::get<Onsets>(good), (Onsets{8, {1, 2, 4, 5, 7}}));
    EXPECT_EQ(evaluator.evaluatedNames(), (std::vector<std::string>{"good"}));
}
