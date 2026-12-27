// SPDX-License-Identifier: Apache-2.0
//
// Lengths and dynamics (docs/language-design.md §3.11): what the conformance cases do not reach,
// which is the library's own types and limits.
#include <groovespec/capabilities.h>
#include <groovespec/document.h>
#include <groovespec/perform.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

using namespace groovespec;

namespace {

// One lane that lists both, with a play and then `more`.
std::string document(const std::string& more) {
  return R"({"schemaVersion": 6, "seed": 3, "meter": "4/4", "ensemble": {"lanes": {"cello": {"pulse": "1/16",
      "lengths": ["2/16", "1/16", "1/2"], "dynamics": ["mf", "pp", "fff"]}}},
    "statements": [{"play": {"lane": "cello", "pattern": {"euclid": [13, 16]}}})" +
         more + "]}";
}

const std::string kChosen = R"(, {"length": {"lane": "cello", "where": [{"use": "1/2", "in": {"residue": [16, [0]]}}], "else": "1/8"}},
    {"dynamic": {"lane": "cello", "cycle": ["mf", "fff", "mf"]}})";
const std::string kDrawn = R"(, {"law": {"lane": "cello", "length": {"1/2": 1, "1/8": 2}}}, {"law": {"lane": "cello", "dynamic": {"fff": 1, "pp": 2, "mf": 0}}})";
const std::string kProcesses = R"(, {"process": {"type": "phase-shift-lock", "lane": "cello", "span": [0, 5], "offset": 30}},
    {"process": {"type": "break", "lanes": ["cello"], "every": {"bars": 4}, "length": {"bars": 1}}})";

bool fails(const Document& doc) {
  const auto r = check(doc, Capabilities{});
  const auto* e = std::get_if<Error>(&r);
  return e && e->kind == Error::Kind::InvalidArgument;
}

}  // namespace

TEST(Length, IsKeptAsWritten) {
  const auto doc = std::get<Document>(read(document(kChosen)));
  EXPECT_EQ(doc.lanes[0].lengths, (std::vector<Pulse>{{1, 8}, {1, 16}, {1, 2}}));
  EXPECT_EQ(doc.lanes[0].dynamics, (std::vector<Dynamic>{Dynamic::mf, Dynamic::pp, Dynamic::fff}));
  ASSERT_EQ(doc.choices.size(), 2u);
  EXPECT_EQ(doc.choices[0].of, Choice::Of::Length);
  EXPECT_EQ(doc.choices[0].where.at(0).use, 2);
  EXPECT_EQ(doc.choices[0].otherwise, 0);
  EXPECT_EQ(doc.choices[1].of, Choice::Of::Dynamic);
  EXPECT_EQ(doc.choices[1].cycle, (std::vector<std::int64_t>{0, 2, 0}));
  const auto law = std::get<Document>(read(document(kDrawn)));
  EXPECT_EQ(law.laws.at(0).kind, Law::Kind::Length);
  EXPECT_EQ(law.laws.at(1).kind, Law::Kind::Dynamic);
  EXPECT_EQ(law.laws[0].weights.size(), 2u);
}

TEST(Length, AMarkIsWrittenAsItIsRead) {
  std::string all;
  for (const Dynamic mark : {Dynamic::ppp, Dynamic::pp, Dynamic::p, Dynamic::mp, Dynamic::mf, Dynamic::f, Dynamic::ff, Dynamic::fff})
    all += toString(mark) + " ";
  EXPECT_EQ(all, "ppp pp p mp mf f ff fff ");
}

// The list of an entry's hits is what hitAt says pulse by pulse, chosen or drawn, whatever processes act.
TEST(Length, HitsOfAnEntryAreAsHitAt) {
  for (const std::string& more : {std::string(), kChosen, kDrawn}) {
    const auto r = perform(document(more + kProcesses));
    ASSERT_TRUE(std::holds_alternative<Performance>(r));
    const PerformedLane& lane = std::get<Performance>(r).lanes.at(0);
    PlacedPassage entry;
    entry.length = Time{13, 1};
    const auto got = std::get<std::vector<TimedHit>>(hitsOf(entry, lane));
    std::size_t i = 0;
    std::set<std::pair<std::string, Dynamic>> taken;
    for (std::int64_t pulse = 0; pulse < 13 * 16; ++pulse) {
      const auto hit = hitAt(lane, pulse);
      if (!hit) continue;
      ASSERT_LT(i, got.size());
      EXPECT_EQ(got[i].at.num * 16, pulse * got[i].at.den);
      ASSERT_TRUE(hit->length && hit->dynamic);
      EXPECT_EQ(got[i].length, hit->length) << pulse;
      EXPECT_EQ(got[i].dynamic, hit->dynamic) << pulse;
      taken.emplace(toString(*hit->length), *hit->dynamic);
      ++i;
    }
    EXPECT_EQ(i, got.size());
    EXPECT_GT(i, 50u);
    EXPECT_EQ(taken.size(), more.empty() ? 1u : 4u);
  }
}

TEST(Length, ALaneThatListsNeitherHasNeither) {
  const auto r = perform(R"({"schemaVersion": 6, "ensemble": {"lanes": {"hat": {"pulse": "1/16"}}},
    "statements": [{"play": {"lane": "hat", "pattern": {"euclid": [1, 4]}}}]})");
  const PerformedLane& lane = std::get<Performance>(r).lanes.at(0);
  EXPECT_TRUE(lane.lengths.empty() && lane.dynamics.empty() && lane.hits.lengths.empty() && lane.hits.dynamics.empty());
  const auto hit = hitAt(lane, 0);
  ASSERT_TRUE(hit);
  EXPECT_FALSE(hit->length || hit->dynamic);
}

TEST(Length, APeriodTooLongIsAtTheStatement) {
  Limits limits;
  limits.maxPeriod = 47;
  const std::string text = document(R"(, {"length": {"lane": "cello", "cycle": ["1/8", "1/8", "1/2"]}})");
  const auto r = perform(text, {}, limits);
  const Refusal& refusal = std::get<std::vector<Refusal>>(r).at(0);
  EXPECT_EQ(refusal.kind, "period-too-long");
  EXPECT_EQ(refusal.pointer, std::optional<std::string>("/statements/1/length"));
  EXPECT_EQ(refusal.needs, 48);
  limits.maxPeriod = 48;
  EXPECT_TRUE(std::holds_alternative<Performance>(perform(text, {}, limits)));
}

// Each passage that plays the lane holds its lists.
TEST(Length, WorkIsCounted) {
  std::string lengths, passages;
  for (int i = 1; i <= 20000; ++i) lengths += std::string(i > 1 ? ", " : "") + "\"1/" + std::to_string(i) + "\"";
  for (int i = 0; i < 2000; ++i)
    passages += std::string(i ? ", " : "") + "\"p" + std::to_string(i) + R"(": {"statements": [{"play": {"lane": "a", "pattern": {"euclid": [1, 1]}}}]})";
  const auto r = perform(R"({"schemaVersion": 6, "ensemble": {"lanes": {"a": {"pulse": "1/16", "lengths": [)" + lengths +
                         R"(]}}}, "passages": {)" + passages + R"(}, "arrangement": [{"passage": "p0", "pulses": 1, "of": "a"}]})");
  ASSERT_TRUE(std::holds_alternative<std::vector<Refusal>>(r));
  EXPECT_EQ(std::get<std::vector<Refusal>>(r).at(0).kind, "too-much-work");
}

TEST(Length, BuiltInCode) {
  const Document chosen = std::get<Document>(read(document(kChosen))), drawn = std::get<Document>(read(document(kDrawn)));
  EXPECT_FALSE(fails(chosen));
  EXPECT_FALSE(fails(drawn));
  for (const std::int64_t place : {std::int64_t{-1}, std::int64_t{3}, std::numeric_limits<std::int64_t>::max()}) {
    Document doc = chosen;
    doc.choices[0].otherwise = place;
    EXPECT_TRUE(fails(doc)) << place;
    doc = chosen;
    doc.choices[1].cycle[0] = place;
    EXPECT_TRUE(fails(doc)) << place;
    for (const std::size_t law : {0u, 1u}) {
      doc = drawn;
      doc.laws[law].weights = {{place, 1}};
      EXPECT_TRUE(fails(doc)) << place;
    }
  }
  for (const Document& good : {chosen, drawn}) {
    Document doc = good;
    doc.lanes[0].lengths.clear();
    EXPECT_TRUE(fails(doc));
    doc = good;
    doc.lanes[0].dynamics.clear();
    EXPECT_TRUE(fails(doc));
  }
}

TEST(Length, WhatAnEngineDeclares) {
  const auto r = readCapabilities(R"({"capabilitiesVersion": 6, "operators": [], "lengths": true, "dynamics": false, "laws": ["dynamic", "length"]})");
  const auto& caps = std::get<Capabilities>(r);
  EXPECT_TRUE(caps.lengths);
  EXPECT_FALSE(caps.dynamics);
  EXPECT_EQ(caps.laws, (std::set<std::string>{"dynamic", "length"}));
  const auto refusedAt = [](const std::string& rest, const std::string& pointer) {
    const auto refused = readCapabilities(R"({"operators": [], )" + rest + "}");
    const auto* problem = std::get_if<Error>(&refused);
    return problem && problem->message.find(pointer) != std::string::npos;
  };
  EXPECT_TRUE(refusedAt(R"("capabilitiesVersion": 5, "lengths": true)", "/lengths"));
  EXPECT_TRUE(refusedAt(R"("capabilitiesVersion": 5, "dynamics": false)", "/dynamics"));
  EXPECT_TRUE(refusedAt(R"("capabilitiesVersion": 5, "laws": ["length"])", "/laws"));
  EXPECT_TRUE(refusedAt(R"("capabilitiesVersion": 5, "laws": ["dynamic"])", "/laws"));
  EXPECT_TRUE(refusedAt(R"("capabilitiesVersion": 6, "lengths": 1)", "/lengths"));
  EXPECT_TRUE(refusedAt(R"("capabilitiesVersion": 6, "dynamics": null)", "/dynamics"));
  EXPECT_EQ(describe(Missing{0, "cello", "lengths", "", 0, 0}), "lane 'cello' says how long its notes last, which this engine does not support");
  EXPECT_EQ(describe(Missing{0, "cello", "dynamics", "", 0, 0}), "lane 'cello' says how loud its notes are, which this engine does not support");
}
