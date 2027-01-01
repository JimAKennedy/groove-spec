// SPDX-License-Identifier: Apache-2.0
//
// What a pattern contains, asked without listing its period (design §3.9).
#include <groovespec/evaluate.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <random>
#include <string>
#include <utility>
#include <variant>
#include <vector>

using namespace groovespec;

namespace {

using V = std::vector<std::int64_t>;
constexpr std::int64_t kMax = std::numeric_limits<std::int64_t>::max(), kMin = std::numeric_limits<std::int64_t>::min();

V within(const Pattern& p, std::int64_t low, std::int64_t high, const PatternTable& table = {}) {
  auto r = Evaluator(table).within(p, low, high);
  if (const auto* e = std::get_if<Error>(&r)) ADD_FAILURE() << e->message;
  return std::holds_alternative<V>(r) ? std::get<V>(r) : V{};
}

Error refused(const Pattern& p, const PatternTable& table = {}, std::int64_t low = -5, std::int64_t high = 5, Limits limits = {}) {
  auto r = Evaluator(table, limits).within(p, low, high);
  EXPECT_TRUE(std::holds_alternative<Error>(r));
  return std::holds_alternative<Error>(r) ? std::get<Error>(r) : Error{};
}

// A pattern of small periods, which may refer to the names already in `table`.
Pattern some(std::mt19937& random, int depth, const std::vector<std::string>& names) {
  const auto among = [&](std::int64_t low, std::int64_t high) {
    return low + static_cast<std::int64_t>(random() % static_cast<std::uint64_t>(high - low + 1));
  };
  const auto part = [&](std::int64_t of) {
    V out;
    for (std::int64_t i = 0; i < of; ++i)
      if (among(0, 2) == 0) out.push_back(i);
    if (out.empty()) out.push_back(among(0, of - 1));
    return out;
  };
  switch (among(0, depth > 0 ? 8 : 3)) {
    case 0: {
      const std::int64_t n = among(1, 13);
      return Pattern::euclid(among(0, n), n);
    }
    case 1: {
      const std::int64_t m = among(1, 13);
      return Pattern::residue(m, part(m));
    }
    case 2: {
      V cells;
      for (std::int64_t i = among(1, 4); i > 0; --i) cells.push_back(among(1, 4));
      return Pattern::cells(cells);
    }
    case 3: {
      const std::int64_t m = among(1, 13);
      return Pattern::fixed(among(0, 9) == 0 ? V{} : part(m), m);
    }
    case 4: return Pattern::unite({some(random, depth - 1, names), some(random, depth - 1, names)});
    case 5: return Pattern::intersect({some(random, depth - 1, names), some(random, depth - 1, names)});
    case 6: return Pattern::complement(some(random, depth - 1, names));
    case 7: return Pattern::rotate(some(random, depth - 1, names), among(0, 9) == 0 ? (among(0, 1) ? kMin : kMax) : among(-40, 40));
    default: return names.empty() ? Pattern::euclid(1, 3) : Pattern::ref(names[random() % names.size()]);
  }
}

}  // namespace

TEST(Within, AgreesWithThePeriodListed) {
  std::mt19937 random(20261227);
  for (int i = 0; i < 1500; ++i) {
    PatternTable table;
    std::vector<std::string> names;
    for (const char* name : {"a", "b", "c"}) {
      table.emplace(name, some(random, 2, names));
      names.push_back(name);
    }
    const Pattern p = some(random, 2, names);
    const auto listed = evaluate(p, table, Limits{kMax / 2, kMax});
    ASSERT_TRUE(std::holds_alternative<Onsets>(listed));
    const Onsets& onsets = std::get<Onsets>(listed);
    if (onsets.period > 100000) continue;
    std::vector<bool> holds(static_cast<std::size_t>(onsets.period));
    for (const std::int64_t n : onsets.pulses) holds[static_cast<std::size_t>(n)] = true;
    V expected;
    for (std::int64_t n = -60; n <= 60; ++n)
      if (holds[static_cast<std::size_t>((n % onsets.period + onsets.period) % onsets.period)]) expected.push_back(n);
    ASSERT_EQ(within(p, -60, 60, table), expected) << i;
  }
}

TEST(Within, AnswersForASieveOnFivePrimes) {
  const Pattern sieve = Pattern::unite({Pattern::residue(11, {2}), Pattern::residue(13, {5}), Pattern::residue(17, {0}),
                                        Pattern::residue(19, {7}), Pattern::residue(23, {11})});
  EXPECT_EQ(within(sieve, -24, 24), (V{-21, -20, -17, -12, -9, -8, 0, 2, 5, 7, 11, 13, 17, 18, 24}));
  EXPECT_TRUE(std::holds_alternative<Error>(evaluate(sieve)));  // its period is beyond the limit
}

TEST(Within, AnswersThoughNoIntegerHoldsThePeriod) {
  std::vector<Pattern> parts;
  for (const std::int64_t m : {kMax, kMax - 1, kMax - 2}) parts.push_back(Pattern::residue(m, {3}));
  EXPECT_EQ(within(Pattern::unite(parts), 0, 10), (V{3}));
  EXPECT_EQ(within(Pattern::residue(kMax, {0}), kMax - 1, kMax), (V{kMax}));
  EXPECT_EQ(within(Pattern::residue(kMax, {0}), kMin, kMin + 1), (V{kMin + 1}));
}

TEST(Within, TurnsByAnyAmountExactly) {
  // Three turns whose sum no integer of 64 bits holds.
  Pattern p = Pattern::residue(7, {0});
  for (int i = 0; i < 3; ++i) p = Pattern::rotate(std::move(p), kMax);  // each is 0 modulo 7
  EXPECT_EQ(within(p, -8, 8), (V{-7, 0, 7}));
  EXPECT_EQ(within(Pattern::rotate(Pattern::residue(7, {0}), kMin), -8, 8), (V{-8, -1, 6}));
}

TEST(Within, GivesTheEndsOfTheRange) {
  EXPECT_EQ(within(Pattern::residue(1, {0}), -2, 3), (V{-2, -1, 0, 1, 2, 3}));
  EXPECT_EQ(within(Pattern::residue(4, {1}), -3, 5), (V{-3, 1, 5}));
  EXPECT_EQ(within(Pattern::residue(4, {1}), 2, 4), V{});
}

TEST(Within, RefusesWhatEvaluationRefuses) {
  EXPECT_EQ(refused(Pattern::residue(0, {0})).kind, Error::Kind::InvalidArgument);
  EXPECT_EQ(refused(Pattern::unite({})).kind, Error::Kind::InvalidArgument);
  EXPECT_EQ(refused(Pattern::cells({2, 0})).kind, Error::Kind::InvalidArgument);
  const Error unknown = refused(Pattern::unite({Pattern::ref("x"), Pattern::residue(0, {0})}));
  EXPECT_EQ(unknown.kind, Error::Kind::UnknownName);
  EXPECT_EQ(unknown.name, "x");
  const PatternTable round = {{"a", Pattern::rotate(Pattern::ref("b"), 1)}, {"b", Pattern::complement(Pattern::ref("a"))}};
  const Error circular = refused(Pattern::ref("a"), round);
  EXPECT_EQ(circular.kind, Error::Kind::CircularName);
  EXPECT_EQ(circular.name, "a");
}

TEST(Within, CountsItsWork) {
  EXPECT_EQ(refused(Pattern::residue(1, {0}), {}, 0, 2000, Limits{65536, 1000}).kind, Error::Kind::TooMuchWork);
  EXPECT_EQ(refused(Pattern::residue(1, {0}), {}, kMin, kMax, Limits{65536, kMax}).kind, Error::Kind::TooMuchWork);
  // Each name refers twice to the one before it, turned, so the work doubles with each.
  PatternTable table = {{"n0", Pattern::residue(3, {0})}};
  std::int64_t by = 1;
  for (int i = 1; i < 40; ++i, by = by * 2 % 1000003) {
    const Pattern last = Pattern::ref("n" + std::to_string(i - 1));
    table.emplace("n" + std::to_string(i), Pattern::unite({last, Pattern::rotate(last, by * 1000)}));
  }
  EXPECT_EQ(refused(Pattern::ref("n39"), table).kind, Error::Kind::TooMuchWork);
}

TEST(Within, FollowsALongChainOfNames) {
  PatternTable table = {{"n0", Pattern::residue(5, {0})}};
  for (int i = 1; i <= 20000; ++i) table.emplace("n" + std::to_string(i), Pattern::rotate(Pattern::ref("n" + std::to_string(i - 1)), 1));
  EXPECT_EQ(within(Pattern::ref("n20000"), -5, 5, table), (V{-5, 0, 5}));
  EXPECT_EQ(within(Pattern::ref("n19999"), -5, 5, table), (V{-1, 4}));
}

TEST(Within, KeepsApartFromEvaluation) {
  const PatternTable table = {{"wide", Pattern::unite({Pattern::residue(65535, {0}), Pattern::residue(65536, {1})})}, {"fine", Pattern::residue(4, {0})}};
  Evaluator evaluator(table);
  ASSERT_TRUE(std::holds_alternative<V>(evaluator.within(Pattern::ref("wide"), 0, 9)));
  EXPECT_FALSE(evaluator.evaluateName("wide"));  // met, and found right
  EXPECT_EQ(evaluator.evaluatedNames(), (std::vector<std::string>{"wide"}));
  EXPECT_TRUE(std::holds_alternative<Error>(evaluator.evaluate(Pattern::ref("wide"))));  // whose period is too long to list
  EXPECT_TRUE(std::holds_alternative<Onsets>(evaluator.evaluate(Pattern::ref("fine"))));
  ASSERT_TRUE(std::holds_alternative<V>(evaluator.within(Pattern::ref("fine"), 0, 9)));
  EXPECT_EQ(evaluator.evaluatedNames(), (std::vector<std::string>{"wide", "fine"}));
}

// Counted from elsewhere, a pattern is the same one turned the other way.
TEST(Within, CountsFromElsewhere) {
  std::mt19937 random(11);
  for (int i = 0; i < 400; ++i) {
    const Pattern p = some(random, 3, {});
    const auto by = static_cast<std::int64_t>(random() % 81) - 40;
    for (const std::int64_t beyond : {by, kMax, kMin + 1}) {
      const auto r = Evaluator({}).within(p, -30, 30, beyond);
      ASSERT_TRUE(std::holds_alternative<V>(r));
      EXPECT_EQ(std::get<V>(r), within(Pattern::rotate(p, -beyond), -30, 30)) << i << " by " << beyond;
    }
    // The least number has no positive, so it is a turn by one less and by one.
    const auto r = Evaluator({}).within(p, -30, 30, kMin);
    EXPECT_EQ(std::get<V>(r), within(Pattern::rotate(Pattern::rotate(p, kMax), 1), -30, 30)) << i;
  }
}
