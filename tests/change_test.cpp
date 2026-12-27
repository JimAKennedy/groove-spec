// SPDX-License-Identifier: Apache-2.0
//
// Moduli that change and lanes that change (docs/language-design.md §3.1, §3.5): what the
// conformance cases do not reach, which is the library's own types and limits.
#include <groovespec/capabilities.h>
#include <groovespec/document.h>
#include <groovespec/evaluate.h>
#include <groovespec/pattern.h>
#include <groovespec/perform.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

using namespace groovespec;

namespace {

using V = std::vector<std::int64_t>;

const Pattern kThree = Pattern::residue(8, {3});

Error::Kind faultOf(const Pattern& pattern, const PatternTable& table = {}) {
  const auto r = evaluate(pattern, table);
  const auto* e = std::get_if<Error>(&r);
  EXPECT_NE(e, nullptr);
  return e ? e->kind : Error::Kind::PassageLength;
}

std::string document(const std::string& play, const std::string& more = "") {
  return R"({"schemaVersion": 7, "seed": 7, "meter": "4/4", "ensemble": {"lanes": {"a": {"pulse": "1/16", "pitch": {"unit": "1/12 octave", "range": [-9, 9]}}}},
    "statements": [{"play": {"lane": "a", "pattern": {"euclid": [3, 8]})" + play + "}}" + more + "]}";
}

PerformedLane laneOf(const std::string& text) {
  const auto r = perform(text);
  const auto* p = std::get_if<Performance>(&r);
  EXPECT_NE(p, nullptr) << text;
  return p ? p->lanes.at(0) : PerformedLane{};
}

}  // namespace

TEST(Moduli, IsKeptAsWritten) {
  const Pattern p = Pattern::moduli(kThree, {{8, 7}, {5, 6}}, Pattern::Room::Drop);
  EXPECT_EQ(p.op(), Pattern::Op::Moduli);
  EXPECT_EQ(p.operands(), (std::vector<Pattern>{kThree}));
  EXPECT_EQ(p.list(), (V{8, 7, 5, 6}));
  EXPECT_EQ(p.ints(), (V{1}));
  EXPECT_EQ(Pattern::moduli(kThree, {{8, 7}}).ints(), (V{0}));
  EXPECT_NE(Pattern::moduli(kThree, {{8, 7}}), Pattern::moduli(kThree, {{8, 7}}, Pattern::Room::Drop));
}

TEST(Moduli, BuiltInCode) {
  EXPECT_EQ(faultOf(Pattern::moduli(kThree, {{8, 7}, {8, 6}})), Error::Kind::InvalidArgument);
  EXPECT_EQ(faultOf(Pattern::moduli(kThree, {})), Error::Kind::InvalidArgument);
  EXPECT_EQ(faultOf(Pattern::moduli(kThree, {{8, 0}})), Error::Kind::InvalidArgument);
}

TEST(Moduli, TheNewPeriodMeetsTheLimit) {
  EXPECT_EQ(faultOf(Pattern::moduli(kThree, {{8, 100000}})), Error::Kind::PeriodTooLong);
  // One that is too long as written, and not as changed, is right.
  const auto r = evaluate(Pattern::moduli(Pattern::residue(1000000, {999999}), {{1000000, 7}}));
  ASSERT_TRUE(std::holds_alternative<Onsets>(r));
  EXPECT_EQ(std::get<Onsets>(r).pulses, (V{999999 % 7}));
}

TEST(Moduli, OneEvaluatorKeepsEachWayANameIsRead) {
  const PatternTable table{{"a", kThree}};
  Evaluator evaluator(table);
  const auto periodOf = [&](const Pattern& p) { return std::get<Onsets>(evaluator.evaluate(p)).period; };
  const Pattern a = Pattern::ref("a");
  for (int i = 0; i < 2; ++i) {
    EXPECT_EQ(periodOf(Pattern::moduli(a, {{8, 7}})), 7);
    EXPECT_EQ(periodOf(a), 8);
    EXPECT_EQ(periodOf(Pattern::moduli(a, {{8, 5}})), 5);
    EXPECT_EQ(std::get<V>(evaluator.within(Pattern::moduli(a, {{8, 7}}), -7, 7)), (V{-4, 3}));
    EXPECT_EQ(std::get<V>(evaluator.within(a, -7, 7)), (V{-5, 3}));
  }
  EXPECT_EQ(evaluator.evaluatedNames(), (std::vector<std::string>{"a"}));
}

TEST(Moduli, ANameThatFailedIsForgotten) {
  const PatternTable table{{"a", Pattern::ref("b")}, {"b", Pattern::moduli(Pattern::ref("c"), {{4, 3}})}, {"c", kThree}};
  Evaluator evaluator(table);
  for (int i = 0; i < 2; ++i) {
    const auto r = evaluator.evaluate(Pattern::moduli(Pattern::ref("a"), {{8, 7}}));
    ASSERT_TRUE(std::holds_alternative<Error>(r));
    EXPECT_EQ(std::get<Error>(r).kind, Error::Kind::InvalidArgument);
  }
  EXPECT_TRUE(std::holds_alternative<Onsets>(evaluator.evaluate(Pattern::moduli(Pattern::ref("c"), {{8, 7}}))));
}

// Names of which each stands under two different changes of the one before double at each step.
TEST(Moduli, ManyWaysToReadANameAreTooMuchWork) {
  PatternTable table{{"n0", Pattern::unite({Pattern::residue(2, {0}), Pattern::residue(3, {0})})}};
  for (int i = 1; i <= 60; ++i) {
    const Pattern before = Pattern::ref("n" + std::to_string(i - 1));
    table.emplace("n" + std::to_string(i), Pattern::unite({Pattern::moduli(before, {{2, 3}, {3, 2}}), Pattern::moduli(before, {{2, 2}})}));
  }
  EXPECT_EQ(faultOf(Pattern::ref("n60"), table), Error::Kind::TooMuchWork);
  Evaluator evaluator(table);
  const auto within = evaluator.within(Pattern::ref("n60"), 0, 5);
  ASSERT_TRUE(std::holds_alternative<Error>(within));
  EXPECT_EQ(std::get<Error>(within).kind, Error::Kind::TooMuchWork);
}

TEST(Moduli, AChainOfNamesDoesNotOverflowTheStack) {
  constexpr int kNames = 2001;  // each exchanges 2 for 3 and back, so the last is changed to 3
  PatternTable table{{"n0", Pattern::residue(2, {1})}};
  for (int i = 1; i <= kNames; ++i)
    table.emplace("n" + std::to_string(i), i % 2 ? Pattern::moduli(Pattern::ref("n" + std::to_string(i - 1)), {{2, 3}})
                                                 : Pattern::moduli(Pattern::ref("n" + std::to_string(i - 1)), {{3, 2}}));
  const auto r = evaluate(Pattern::ref("n" + std::to_string(kNames)), table);
  ASSERT_TRUE(std::holds_alternative<Onsets>(r));
  EXPECT_EQ(std::get<Onsets>(r).period, 3);
}

TEST(Then, IsKeptAsWritten) {
  const auto r = read(document(R"(, "then": [{"at": 2, "pattern": {"euclid": [5, 8]}}])",
                               R"(, {"pitch": {"lane": "a", "cycle": [0], "then": [{"at": 1, "from": {"residue": [5, [0]]}}]}})"));
  const Document& doc = std::get<Document>(r);
  ASSERT_EQ(doc.plays[0].then.size(), 1u);
  EXPECT_EQ(doc.plays[0].then[0].bar, 2);
  EXPECT_EQ(doc.plays[0].then[0].pattern, Pattern::euclid(5, 8));
  EXPECT_EQ(doc.plays[0].then[0].at.line, 2u);
  ASSERT_EQ(doc.choices[0].then.size(), 1u);
  EXPECT_FALSE(doc.choices[0].from.has_value());
}

TEST(Then, BuiltInCode) {
  const Document good = std::get<Document>(
      read(document(R"(, "then": [{"at": 2, "pattern": {"euclid": [5, 8]}}, {"at": 4, "pattern": {"euclid": [3, 8]}}])",
                    R"(, {"pitch": {"lane": "a", "cycle": [0], "then": [{"at": 1, "from": {"residue": [5, [0]]}}]}}, {"law": {"lane": "a", "keep": "1/2"}})")));
  const auto fails = [&](const std::function<void(Document&)>& spoil) {
    Document doc = good;
    spoil(doc);
    const auto r = check(doc, Capabilities{});
    const auto* e = std::get_if<Error>(&r);
    return e && e->kind == Error::Kind::InvalidArgument;
  };
  EXPECT_FALSE(fails([](Document&) {}));
  EXPECT_TRUE(fails([](Document& doc) { doc.plays[0].then[0].bar = 0; }));
  EXPECT_TRUE(fails([](Document& doc) { doc.plays[0].then[1].bar = 2; }));
  EXPECT_TRUE(fails([](Document& doc) { doc.choices[0].then[0].bar = -1; }));
  EXPECT_TRUE(fails([](Document& doc) { doc.meter.reset(); }));
  EXPECT_TRUE(fails([](Document& doc) { doc.laws[0].then = doc.choices[0].then; }));  // of a law that keeps
}

TEST(Then, TimesBeyond64BitsAreRefusedAtThePlay) {
  for (const auto& [play, more] : {std::pair<std::string, std::string>{R"(, "then": [{"at": 9223372036854775807, "pattern": {"euclid": [5, 8]}}])", ""},
                                   {"", R"(, {"pitch": {"lane": "a", "cycle": [0], "then": [{"at": 9223372036854775807, "from": {"residue": [5, [0]]}}]}})"}}) {
    const auto r = perform(document(play, more));
    const auto* refusals = std::get_if<std::vector<Refusal>>(&r);
    ASSERT_NE(refusals, nullptr);
    EXPECT_EQ(refusals->at(0).kind, "period-too-long");
    EXPECT_EQ(refusals->at(0).pointer, "/statements/0/play");
  }
}

TEST(Then, AStretchThatIsTooLongIsRefusedAtItsStatement) {
  const auto r = perform(document(R"(, "accent": {"residue": [997, [0]]}, "then": [{"at": 2, "pattern": {"residue": [991, [0]]}}])"));
  const auto* refusals = std::get_if<std::vector<Refusal>>(&r);
  ASSERT_NE(refusals, nullptr);
  EXPECT_EQ(refusals->at(0).kind, "period-too-long");
  EXPECT_EQ(refusals->at(0).pointer, "/statements/0/play");
  EXPECT_EQ(refusals->at(0).needs, 991 * 997);
}

TEST(Then, GivesEachStretchAtItsPulse) {
  const PerformedLane lane = laneOf(document(R"(, "then": [{"at": 2, "pattern": {"euclid": [5, 8]}}, {"at": 4, "pattern": {"euclid": [0, 8]}}])"));
  ASSERT_EQ(lane.then.size(), 2u);
  EXPECT_EQ(lane.then[0].atPulse, 32);
  EXPECT_EQ(lane.then[0].at, (Time{2, 1}));
  EXPECT_EQ(lane.then[0].lane.name, "a");
  EXPECT_TRUE(lane.then[0].lane.then.empty());
  EXPECT_FALSE(sounds(lane, 31));
  EXPECT_TRUE(sounds(lane, 34));  // the second of the five
  EXPECT_FALSE(sounds(lane, 64));
}

TEST(Then, ListsHitsAcrossChangesWithinTheLimit) {
  const PerformedLane lane = laneOf(document(R"(, "then": [{"at": 1, "pattern": {"euclid": [0, 8]}}, {"at": 2, "pattern": {"euclid": [5, 8]}}])"));
  const PlacedPassage entry{"", {0, 1}, {3, 1}, 0};
  Limits limits;
  limits.maxWork = 16;  // two threes and two fives
  const auto r = hitsOf(entry, lane, limits);
  ASSERT_TRUE(std::holds_alternative<std::vector<TimedHit>>(r));
  EXPECT_EQ(std::get<std::vector<TimedHit>>(r).size(), 16u);
  limits.maxWork = 15;
  EXPECT_TRUE(std::holds_alternative<Error>(hitsOf(entry, lane, limits)));
}

// What each stretch copies is counted, so that many changes of a long statement end soon.
TEST(Then, ManyChangesOfALongCycleAreTooMuchWork) {
  std::string cycle = "0", then;
  for (int i = 1; i < 8000; ++i) cycle += ", 0";
  for (int i = 1; i <= 3000; ++i) then += std::string(i == 1 ? "" : ", ") + R"({"at": )" + std::to_string(i) + R"(, "pattern": {"euclid": [0, 8]}})";
  const auto r = perform(document(R"(, "then": [)" + then + "]", R"(, {"pitch": {"lane": "a", "cycle": [)" + cycle + "]}}"));
  const auto* refusals = std::get_if<std::vector<Refusal>>(&r);
  ASSERT_NE(refusals, nullptr);
  EXPECT_EQ(refusals->at(0).kind, "too-much-work");
}

TEST(Then, ADeclarationSaysHowManyChanges) {
  const auto caps = [](const std::string& rest) { return readCapabilities(R"({"capabilitiesVersion": )" + rest + "}"); };
  EXPECT_EQ(std::get<Capabilities>(caps(R"(7, "operators": ["moduli"], "maxChanges": 3)")).maxChanges, 3);
  EXPECT_EQ(std::get<Capabilities>(caps(R"(7, "operators": [])")).maxChanges, 0);
  Missing one{0, "a", "changes", "", 1, 0};
  EXPECT_EQ(describe(one), "lane 'a' changes once as it plays; this engine's limit is 0");
  one.needs = 3;
  EXPECT_EQ(describe(one), "lane 'a' changes 3 times as it plays; this engine's limit is 0");
}
