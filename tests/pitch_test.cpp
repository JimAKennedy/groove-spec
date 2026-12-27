// SPDX-License-Identifier: Apache-2.0
//
// Tuning (docs/language-design.md §3.9): what the conformance cases do not reach, which is the
// library's own types and limits. What it shares with voices is in voice_test.cpp.
#include <groovespec/capabilities.h>
#include <groovespec/document.h>
#include <groovespec/perform.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <variant>
#include <vector>

using namespace groovespec;

namespace {

constexpr std::int64_t kMost = std::numeric_limits<std::int64_t>::max();
constexpr std::int64_t kLeast = std::numeric_limits<std::int64_t>::min();

std::string document(const std::string& pitch, const std::string& range = "[-3, 4]") {
  return R"({"schemaVersion": 4, "meter": "4/4", "ensemble": {"lanes": {"bass": {"pulse": "1/16",
      "pitch": {"unit": "2/24 octave", "range": )" + range + R"(}}}},
    "statements": [{"play": {"lane": "bass", "pattern": {"euclid": [5, 16]}}}, {"pitch": {"lane": "bass", )" +
         pitch + "}}]}";
}

const std::string kInTurn = R"("cycle": [0, -3, 4])";
const std::string kByPlace = R"("where": [{"use": 4, "in": {"residue": [16, [0]]}}], "else": -3)";

std::vector<std::string> reasons(const std::string& text, const Capabilities& engine) {
  std::vector<std::string> out;
  const auto r = perform(text, engine);
  if (const auto* refusals = std::get_if<std::vector<Refusal>>(&r))
    for (const Refusal& each : *refusals) out.push_back(each.reason);
  return out;
}

}  // namespace

TEST(Pitch, IsKeptAsWritten) {
  const auto turn = std::get<Document>(read(document(kInTurn)));
  ASSERT_TRUE(turn.lanes[0].tuning);
  EXPECT_EQ(turn.lanes[0].tuning->unit, (Pulse{1, 12}));
  EXPECT_EQ(turn.lanes[0].tuning->low, -3);
  EXPECT_EQ(turn.lanes[0].tuning->high, 4);
  ASSERT_EQ(turn.choices.size(), 1u);
  EXPECT_EQ(turn.choices[0].of, Choice::Of::Step);
  EXPECT_EQ(turn.choices[0].cycle, (std::vector<std::int64_t>{0, -3, 4}));
  const auto place = std::get<Document>(read(document(kByPlace)));
  EXPECT_EQ(place.choices[0].where.at(0).use, 4);
  EXPECT_EQ(place.choices[0].otherwise, -3);
}

// The list of an entry's hits is what hitAt says pulse by pulse, with steps no 32 bits hold.
TEST(Pitch, HitsOfAnEntryAreAsHitAt) {
  const auto r = perform(
      R"({"schemaVersion": 4, "meter": "4/4", "ensemble": {"lanes": {"bass": {"pulse": "1/16", "voices": ["soft", "hard"],
            "pitch": {"unit": "1/12 octave", "range": [-9223372036854775808, 9223372036854775807]}}}},
        "passages": {"A": {"statements": [
          {"play": {"lane": "bass", "pattern": {"euclid": [5, 16]}}},
          {"pitch": {"lane": "bass", "cycle": [0, -9223372036854775808, 9223372036854775807]}},
          {"voice": {"lane": "bass", "cycle": ["soft", "hard"]}},
          {"process": {"type": "phase-shift-lock", "lane": "bass", "span": [0, 5], "offset": -9}},
          {"process": {"type": "construction", "lane": "bass", "span": [0, 3]}}]}},
        "arrangement": [{"passage": "A", "bars": 13}]})");
  ASSERT_TRUE(std::holds_alternative<Performance>(r));
  const auto& p = std::get<Performance>(r);
  const PerformedLane& lane = p.passages[0].lanes[0];
  const auto got = std::get<std::vector<TimedHit>>(hitsOf(p.arrangement[0], lane));
  std::size_t i = 0, far = 0;
  for (std::int64_t pulse = 0; pulse < 13 * 16; ++pulse) {
    const auto hit = hitAt(lane, pulse);
    if (!hit) continue;
    ASSERT_LT(i, got.size());
    EXPECT_EQ(got[i].voice, hit->voice) << pulse;
    EXPECT_EQ(got[i].step, hit->step) << pulse;
    EXPECT_TRUE(hit->step == 0 || hit->step == kLeast || hit->step == kMost) << hit->step;
    if (hit->step != 0) ++far;
    ++i;
  }
  EXPECT_EQ(i, got.size());
  EXPECT_GT(far, 20u);
}

TEST(Pitch, ALaneWithoutAChoiceIsAtItsOwnSound) {
  const auto r = perform(
      R"({"schemaVersion": 4, "ensemble": {"lanes": {"bass": {"pulse": "1/16", "pitch": {"unit": "1/12 octave", "range": [0, 5]}}}},
        "statements": [{"play": {"lane": "bass", "pattern": {"euclid": [1, 4]}}}]})");
  const PerformedLane& lane = std::get<Performance>(r).lanes.at(0);
  EXPECT_FALSE(lane.unit);
  EXPECT_TRUE(lane.hits.steps.empty());
  EXPECT_EQ(hitAt(lane, 0)->step, 0);
}

TEST(Pitch, APeriodTooLongIsAtThePitch) {
  Limits limits;
  limits.maxPeriod = 47;
  const auto r = perform(document(kInTurn), {}, limits);
  const auto& refusals = std::get<std::vector<Refusal>>(r);
  ASSERT_EQ(refusals.size(), 1u);
  EXPECT_EQ(refusals[0].kind, "period-too-long");
  EXPECT_EQ(refusals[0].pointer, std::optional<std::string>("/statements/1/pitch"));
}

TEST(Pitch, BuiltInCode) {
  const Document good = std::get<Document>(read(document(kInTurn)));
  const auto fails = [](const Document& doc) {
    const auto r = check(doc, Capabilities{});
    const auto* e = std::get_if<Error>(&r);
    return e && e->kind == Error::Kind::InvalidArgument;
  };
  EXPECT_FALSE(fails(good));
  for (const std::int64_t step : {std::int64_t{-4}, std::int64_t{5}, kMost, kLeast}) {
    Document doc = good;
    doc.choices[0].cycle[1] = step;
    EXPECT_TRUE(fails(doc)) << step;
    doc = std::get<Document>(read(document(kByPlace)));
    EXPECT_FALSE(fails(doc));
    doc.choices[0].otherwise = step;
    EXPECT_TRUE(fails(doc)) << step;
  }
  Document doc = good;
  doc.lanes[0].tuning.reset();
  EXPECT_TRUE(fails(doc));
}

TEST(Pitch, TheRefusalsForAPerson) {
  Capabilities engine;
  engine.operators = {"euclid"};
  EXPECT_EQ(reasons(document(kInTurn), engine),
            (std::vector<std::string>{"lane 'bass' is tuned, which this engine does not support"}));
  engine.pitch = Tunable{{Pulse{1, 24}}, -2, 3};
  EXPECT_EQ(reasons(document(kInTurn), engine),
            (std::vector<std::string>{
                "lane 'bass' is tuned in steps of 1/12 octave, which this engine does not support",
                "lane 'bass' is tuned as far as step -3; this engine's limit is -2",
                "lane 'bass' is tuned as far as step 4; this engine's limit is 3"}));
}

TEST(Pitch, NamesEveryNote) {
  EXPECT_EQ(noteName(0), "C4");
  EXPECT_EQ(noteName(-1), "B3");
  EXPECT_EQ(noteName(-48), "C0");
  EXPECT_EQ(noteName(71), "B9");
  EXPECT_EQ(noteName(-11), "C#3");
  // A name read is the note it names, whichever of its names it is.
  const auto origin = [](const std::string& name) {
    const auto r = read(R"({"schemaVersion": 6, "ensemble": {"lanes": {"cello": {"pulse": "1/16",
        "pitch": {"unit": "1/12 octave", "origin": ")" + name + R"(", "range": [0, 5]}}}},
      "statements": [{"play": {"lane": "cello", "pattern": {"euclid": [1, 4]}}}]})");
    const auto* doc = std::get_if<Document>(&r);
    return doc ? doc->lanes[0].tuning->origin : std::nullopt;
  };
  for (std::int32_t note = -48; note <= 71; ++note) EXPECT_EQ(origin(noteName(note)), note);
  EXPECT_EQ(origin("Cb4"), -1);
  EXPECT_EQ(origin("B#3"), 0);
  EXPECT_EQ(origin("E#4"), origin("F4"));
}

namespace {

const std::string kScale = R"({"schemaVersion": 6, "seed": 7, "ensemble": {"lanes": {"cello": {"pulse": "1/16",
    "pitch": {"unit": "1/24 octave", "origin": "C3", "range": [-24, 24]}}}},
  "statements": [{"play": {"lane": "cello", "pattern": {"euclid": [5, 16]}}}, )";

}  // namespace

TEST(Pitch, AScaleIsKeptAsWritten) {
  const auto turn = std::get<Document>(
      read(kScale + R"({"pitch": {"lane": "cello", "cycle": [0, -1], "from": {"residue": [8, [3]]}}}]})"));
  EXPECT_EQ(turn.lanes[0].tuning->origin, -12);
  EXPECT_EQ(turn.choices.at(0).cycle, (std::vector<std::int64_t>{0, -1}));
  EXPECT_TRUE(turn.choices[0].from);
  EXPECT_GT(turn.choices[0].fromAt.line, 0u);
  const auto law = std::get<Document>(
      read(kScale + R"({"law": {"lane": "cello", "pitch": {"1": 2, "-1": 3}, "from": {"residue": [8, [3]]}}}]})"));
  EXPECT_TRUE(law.laws.at(0).from);
  EXPECT_FALSE(law.laws[0].any);
  EXPECT_EQ(law.laws[0].weights.size(), 2u);
  const auto any = std::get<Document>(read(kScale + R"({"law": {"lane": "cello", "pitch": "any"}}]})"));
  EXPECT_TRUE(any.laws.at(0).any);
  EXPECT_FALSE(any.laws[0].from);
  EXPECT_TRUE(any.laws[0].weights.empty());
}

TEST(Pitch, AScaleBuiltInCode) {
  const auto fails = [](const Document& doc) {
    const auto r = check(doc, Capabilities{});
    const auto* e = std::get_if<Error>(&r);
    return e && e->kind == Error::Kind::InvalidArgument;
  };
  const Document good = std::get<Document>(
      read(kScale + R"({"law": {"lane": "cello", "pitch": {"0": 1}, "from": {"residue": [8, [3]]}}}]})"));
  EXPECT_FALSE(fails(good));
  Document doc = good;
  doc.laws[0].weights.push_back(doc.laws[0].weights[0]);  // the same member twice
  EXPECT_TRUE(fails(doc));
  doc = good;
  doc.laws[0].any = true;  // and weights as well
  EXPECT_TRUE(fails(doc));
  doc.laws[0].weights.clear();
  EXPECT_FALSE(fails(doc));
  doc = good;
  doc.laws[0].like = "A";  // outside a passage
  EXPECT_TRUE(fails(doc));
  doc = good;
  doc.laws[0].kind = Law::Kind::Keep;
  EXPECT_TRUE(fails(doc));
}
