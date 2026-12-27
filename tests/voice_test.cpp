// SPDX-License-Identifier: Apache-2.0
//
// Voices (docs/language-design.md §3.8): what the conformance cases do not reach, which is the
// library's own types and limits.
#include <groovespec/capabilities.h>
#include <groovespec/document.h>
#include <groovespec/perform.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <string>
#include <variant>
#include <vector>

using namespace groovespec;

namespace {

std::string document(const std::string& voice, const std::string& more = "") {
  return R"({"schemaVersion": 4, "meter": "4/4", "ensemble": {"lanes": {"toms": {"pulse": "1/16", "voices": ["low", "high"]}}},
    "statements": [{"play": {"lane": "toms", "pattern": {"euclid": [5, 16]}}}, {"voice": {"lane": "toms", )" +
         voice + "}}" + more + "]}";
}

const std::string kInTurn = R"("cycle": ["low", "low", "high"])";
const std::string kByPlace = R"("where": [{"use": "high", "in": {"residue": [16, [0]]}}], "else": "low")";

Refusal refused(const std::string& text, Limits limits = {}) {
  const auto r = perform(text, {}, limits);
  const auto* refusals = std::get_if<std::vector<Refusal>>(&r);
  return refusals && refusals->size() == 1 ? refusals->front() : Refusal{};
}

}  // namespace

TEST(Voice, IsKeptAsWritten) {
  const auto turn = std::get<Document>(read(document(kInTurn)));
  EXPECT_EQ(turn.lanes[0].voices, (std::vector<std::string>{"low", "high"}));
  ASSERT_EQ(turn.choices.size(), 1u);
  EXPECT_EQ(turn.choices[0].statement, 1u);
  EXPECT_EQ(turn.choices[0].cycle, (std::vector<std::int64_t>{0, 0, 1}));
  EXPECT_TRUE(turn.choices[0].where.empty());
  const auto place = std::get<Document>(read(document(kByPlace)));
  EXPECT_TRUE(place.choices[0].cycle.empty());
  ASSERT_EQ(place.choices[0].where.size(), 1u);
  EXPECT_EQ(place.choices[0].where[0].use, 1);
  EXPECT_TRUE(place.choices[0].where[0].in.pattern);
  EXPECT_EQ(place.choices[0].otherwise, 0);
}

// The list of an entry's hits is what hitAt says pulse by pulse, whatever processes act.
TEST(Voice, HitsOfAnEntryAreAsHitAt) {
  const auto r = perform(
      R"({"schemaVersion": 4, "meter": "4/4", "ensemble": {"lanes": {"toms": {"pulse": "1/16", "voices": ["low", "mid", "high"]}}},
        "passages": {"A": {"statements": [
          {"play": {"lane": "toms", "pattern": {"euclid": [5, 16]}, "accent": {"residue": [8, [0]]}}},
          {"voice": {"lane": "toms", "cycle": ["low", "high", "mid", "high"]}},
          {"process": {"type": "phase-shift-lock", "lane": "toms", "span": [0, 5], "offset": -9}},
          {"process": {"type": "construction", "lane": "toms", "span": [0, 3]}},
          {"process": {"type": "break", "lanes": ["toms"], "every": {"bars": 4}, "length": {"bars": 1}}}]}},
        "arrangement": [{"passage": "A", "bars": 13}]})");
  ASSERT_TRUE(std::holds_alternative<Performance>(r));
  const auto& p = std::get<Performance>(r);
  const PerformedLane& lane = p.passages[0].lanes[0];
  const auto got = std::get<std::vector<TimedHit>>(hitsOf(p.arrangement[0], lane));
  std::size_t i = 0;
  for (std::int64_t pulse = 0; pulse < 13 * 16; ++pulse) {
    const auto hit = hitAt(lane, pulse);
    if (!hit) continue;
    ASSERT_LT(i, got.size());
    EXPECT_EQ(got[i].at.num * 16, pulse * got[i].at.den);
    EXPECT_EQ(got[i].level, hit->level) << pulse;
    EXPECT_EQ(got[i].voice, hit->voice) << pulse;
    ++i;
  }
  EXPECT_EQ(i, got.size());
  EXPECT_GT(i, 20u);
}

TEST(Voice, ALaneWithoutAChoiceHasItsFirst) {
  const auto r = perform(
      R"({"schemaVersion": 4, "ensemble": {"lanes": {"toms": {"pulse": "1/16", "voices": ["low", "high"]}}},
        "statements": [{"play": {"lane": "toms", "pattern": {"euclid": [1, 4]}}}]})");
  const PerformedLane& lane = std::get<Performance>(r).lanes.at(0);
  EXPECT_TRUE(lane.voices.empty());
  EXPECT_TRUE(lane.hits.voices.empty());
  EXPECT_EQ(hitAt(lane, 0)->voice, 0);
}

TEST(Voice, APeriodTooLongIsAtTheVoice) {
  Limits limits;
  limits.maxPeriod = 47;
  const Refusal r = refused(document(kInTurn), limits);
  EXPECT_EQ(r.kind, "period-too-long");
  EXPECT_EQ(r.pointer, std::optional<std::string>("/statements/1/voice"));
  EXPECT_EQ(r.needs, 48);
  EXPECT_EQ(r.limit, 47);
  limits.maxPeriod = 48;
  EXPECT_TRUE(std::holds_alternative<Performance>(perform(document(kInTurn), {}, limits)));
}

// Each place is work, and so is each copy of the names that a passage holds.
TEST(Voice, WorkIsCounted) {
  std::string places, passages;
  for (int i = 0; i < 40; ++i)
    places += std::string(i ? ", " : "") + R"({"use": "low", "in": {"ref": "far"}})";
  const auto many = [&](const std::string& voice) {
    return R"({"schemaVersion": 4, "ensemble": {"lanes": {"toms": {"pulse": "1/16", "voices": ["low", "high"]}}},
      "patterns": {"far": {"residue": [60000, [0]]}},
      "statements": [{"play": {"lane": "toms", "pattern": {"euclid": [1, 1]}}}, {"voice": {"lane": "toms", )" +
           voice + "}}]}";
  };
  Limits limits;
  limits.maxWork = 41 * 60000;
  EXPECT_EQ(refused(many(R"("where": [)" + places + R"(], "else": "low")"), limits).kind, "too-much-work");
  limits.maxWork *= 4;
  EXPECT_NE(refused(many(R"("where": [)" + places + R"(], "else": "low")"), limits).kind, "too-much-work");

  std::string names;
  for (int i = 0; i < 1000; ++i)
    names += std::string(i ? ", " : "") + "\"v" + std::to_string(i) + std::string(120, 'x') + "\"";
  for (int i = 0; i < 500; ++i)
    passages += std::string(i ? ", " : "") + "\"p" + std::to_string(i) +
                R"(": {"statements": [{"play": {"lane": "a", "pattern": {"euclid": [1, 1]}}}, {"voice": {"lane": "a", "cycle": ["v0)" +
                std::string(120, 'x') + R"("]}}]})";
  const Refusal r = refused(
      R"({"schemaVersion": 4, "ensemble": {"lanes": {"a": {"pulse": "1/16", "voices": [)" + names +
      R"(]}}}, "passages": {)" + passages + R"(}, "arrangement": [{"passage": "p0", "pulses": 1, "of": "a"}]})");
  EXPECT_EQ(r.kind, "too-much-work");
}

TEST(Voice, BuiltInCode) {
  const Document good = std::get<Document>(read(document(kInTurn)));
  const auto fails = [](const Document& doc) {
    const auto r = check(doc, Capabilities{});
    const auto* e = std::get_if<Error>(&r);
    return e && e->kind == Error::Kind::InvalidArgument;
  };
  EXPECT_FALSE(fails(good));
  for (const std::int64_t voice : {std::int64_t{-1}, std::int64_t{2}, std::numeric_limits<std::int64_t>::max()}) {
    Document doc = good;
    doc.choices[0].cycle[1] = voice;
    EXPECT_TRUE(fails(doc)) << voice;
    doc = good;
    doc.choices[0].otherwise = voice;
    EXPECT_TRUE(fails(doc)) << voice;
    doc = std::get<Document>(read(document(kByPlace)));
    EXPECT_FALSE(fails(doc));
    doc.choices[0].where[0].use = voice;
    EXPECT_TRUE(fails(doc)) << voice;
  }
  Document doc = good;
  doc.choices[0].cycle.clear();
  EXPECT_TRUE(fails(doc));
  doc = good;
  doc.choices[0].lane = "hat";
  EXPECT_TRUE(fails(doc));
  doc = good;
  doc.lanes[0].voices.clear();
  EXPECT_TRUE(fails(doc));
}

TEST(Voice, TheRefusalForAPerson) {
  Capabilities engine;
  engine.operators = {"euclid"};
  const auto r = perform(document(kInTurn), engine);
  const auto& refusals = std::get<std::vector<Refusal>>(r);
  ASSERT_EQ(refusals.size(), 1u);
  EXPECT_EQ(refusals[0].reason, "lane 'toms' chooses among 2 voices; this engine's limit is 1");
}
