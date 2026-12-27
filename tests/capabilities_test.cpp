// SPDX-License-Identifier: Apache-2.0
#include <gtest/gtest.h>

#include <groovespec/capabilities.h>
#include <groovespec/document.h>

#include <string>
#include <variant>
#include <vector>

#include "documents.h"

namespace {

using groovespec::Capabilities;
using groovespec::Document;
using groovespec::Error;
using groovespec::Missing;
using groovespec::Problem;
using groovespec::Pulse;
using groovespec::Tunable;
using groovespec::testing::documentText;

Document readDoc(const std::string& text) {
  auto r = groovespec::read(text);
  const auto* doc = std::get_if<Document>(&r);
  if (!doc) {
    ADD_FAILURE() << "document refused: " << std::get<std::vector<Problem>>(r).front().reason;
    return {};
  }
  return *doc;
}

Capabilities readCaps(const std::string& text) {
  auto r = groovespec::readCapabilities(text);
  const auto* caps = std::get_if<Capabilities>(&r);
  if (!caps) {
    ADD_FAILURE() << "declaration refused: " << std::get<Error>(r).message;
    return {};
  }
  return *caps;
}

// A document with the given lanes (name, pulse), named patterns, and statements.
std::string docText(const std::string& lanes, const std::string& patterns,
                    const std::string& statements) {
  return "{\"schemaVersion\": 1, \"ensemble\": {\"lanes\": {" + lanes + "}}, \"patterns\": {" +
         patterns + "}, \"statements\": [" + statements + "]}";
}

std::string play(const std::string& lane, const std::string& pattern,
                 const std::string& accent = "") {
  return "{\"play\": {\"lane\": \"" + lane + "\", \"pattern\": " + pattern +
         (accent.empty() ? "" : ", \"accent\": " + accent) + "}}";
}

const char* kAllOperators =
    R"(["euclid", "residue", "cells", "fixed", "union", "intersect", "complement", "rotate", "ref"])";

std::string caps(const std::string& operators, const std::string& rest = "") {
  return "{\"capabilitiesVersion\": 1, \"operators\": " + operators +
         (rest.empty() ? "" : ", " + rest) + "}";
}

std::vector<Missing> expectList(const groovespec::Result<std::vector<Missing>>& r) {
  const auto* list = std::get_if<std::vector<Missing>>(&r);
  if (!list) {
    ADD_FAILURE() << "evaluation error: " << std::get<Error>(r).message;
    return {};
  }
  return *list;
}

Missing op(std::size_t statement, const std::string& lane, const std::string& name) {
  return Missing{statement, lane, "operator", name, 0, 0};
}

const std::string kLaneA = R"("a": {"pulse": "1/16"})";

TEST(Capabilities, RefusesSeventySevenPulses) {
  Capabilities c = readCaps(documentText("capabilities/sixty-four.json"));
  Document d = readDoc(docText(
      R"("b2": {"pulse": "1/16"})", "",
      play("b2", R"({"intersect": [{"residue": [11, [0]]}, {"residue": [7, [0]]}]})")));
  auto list = expectList(groovespec::check(d, c));
  ASSERT_EQ(list.size(), 1u);
  EXPECT_EQ(list[0], (Missing{0, "b2", "period", "", 77, 64}));
}

TEST(Capabilities, ReportsEveryMissingInOrder) {
  Capabilities c = readCaps(
      R"({"capabilitiesVersion": 1, "operators": ["euclid"], "accent": false, "maxLanes": 1, "maxPeriod": 16, "pulses": ["1/16"]})");
  Document d = readDoc(R"({"schemaVersion": 1,
      "ensemble": {"lanes": {"a": {"pulse": "1/16"}, "b": {"pulse": "1/12"}}},
      "patterns": {"x": {"rotate": [{"cells": [3, 3, 2]}, 2]}},
      "statements": [
        {"play": {"lane": "b", "pattern": {"rotate": [{"euclid": [3, 8]}, 1]},
                  "accent": {"residue": [3, [0]]}}},
        {"play": {"lane": "a", "pattern": {"union": [{"ref": "x"}, {"euclid": [1, 4]}]}}}]})");
  auto list = expectList(groovespec::check(d, c));
  std::vector<Missing> want = {
      Missing{std::nullopt, "", "lanes", "", 2, 1},
      op(0, "b", "rotate"),
      op(0, "b", "residue"),
      Missing{0, "b", "accent", "", 0, 0},
      Missing{0, "b", "pulse", "1/12", 0, 0},
      Missing{0, "b", "period", "", 24, 16},
      op(1, "a", "union"),
      op(1, "a", "ref"),
      op(1, "a", "rotate"),
      op(1, "a", "cells"),
  };
  EXPECT_EQ(list, want);
}

TEST(Capabilities, FollowsReferencesIntoEachStatement) {
  Capabilities c = readCaps(caps(R"(["ref", "complement"])"));
  Document d = readDoc(docText(R"("p": {"pulse": "1/16"}, "q": {"pulse": "1/16"})",
                               R"("x": {"cells": [3, 3, 2]})",
                               play("p", R"({"ref": "x"})") + "," +
                                   play("q", R"({"complement": {"ref": "x"}})")));
  auto list = expectList(groovespec::check(d, c));
  EXPECT_EQ(list, (std::vector<Missing>{op(0, "p", "cells"), op(1, "q", "cells")}));
}

TEST(Capabilities, OperatorOncePerStatement) {
  Capabilities c = readCaps(caps(R"(["union"])"));
  Document d = readDoc(docText(kLaneA, "",
                               play("a", R"({"union": [{"euclid": [3, 8]}, {"euclid": [5, 8]}]})")));
  EXPECT_EQ(expectList(groovespec::check(d, c)), (std::vector<Missing>{op(0, "a", "euclid")}));
}

TEST(Capabilities, PeriodIsTheShortestThatRepeats) {
  Capabilities c = readCaps(documentText("capabilities/sixty-four.json"));
  Document d = readDoc(docText(
      R"("a": {"pulse": "1/16"}, "b": {"pulse": "1/16"})", "",
      play("a", R"({"fixed": [0, 40], "steps": 80})") + "," +
          play("b", R"({"fixed": [0, 40], "steps": 80})", R"({"residue": [3, [0]]})")));
  EXPECT_EQ(expectList(groovespec::check(d, c)),
            (std::vector<Missing>{Missing{1, "b", "period", "", 120, 64}}));
}

TEST(Capabilities, PulseIsComparedReduced) {
  Capabilities c = readCaps(caps(kAllOperators, R"("pulses": ["2/32"])"));
  Document d = readDoc(docText(kLaneA, "", play("a", R"({"euclid": [3, 8]})")));
  EXPECT_TRUE(expectList(groovespec::check(d, c)).empty());
}

TEST(Capabilities, EverythingSupportedIsEmpty) {
  Capabilities c = readCaps(documentText("capabilities/sixty-four.json"));
  Document d = readDoc(documentText("valid/psappha.json"));
  EXPECT_TRUE(expectList(groovespec::check(d, c)).empty());
}

const std::string kBad = R"("bad": {"euclid": [5, 4]})";

TEST(Capabilities, EvaluationErrorsComeFirst) {
  Capabilities c = readCaps(caps("[]"));
  Document d = readDoc(docText(kLaneA, "", play("a", R"({"euclid": [5, 4]})")));
  auto r = groovespec::check(d, c);
  const auto* e = std::get_if<Error>(&r);
  ASSERT_NE(e, nullptr);
  EXPECT_EQ(e->kind, Error::Kind::InvalidArgument);
}

TEST(Capabilities, UnusedNamedPatternsAreChecked) {
  Capabilities c = readCaps(documentText("capabilities/sixty-four.json"));
  Document d = readDoc(docText(kLaneA, kBad, play("a", R"({"euclid": [3, 8]})")));
  auto r = groovespec::check(d, c);
  const auto* e = std::get_if<Error>(&r);
  ASSERT_NE(e, nullptr);
  EXPECT_EQ(e->kind, Error::Kind::InvalidArgument);
}

TEST(Capabilities, StatementsBeforeUnusedNames) {
  Capabilities c = readCaps(documentText("capabilities/sixty-four.json"));
  Document d = readDoc(docText(kLaneA, kBad, play("a", R"({"ref": "nowhere"})")));
  auto r = groovespec::check(d, c);
  const auto* e = std::get_if<Error>(&r);
  ASSERT_NE(e, nullptr);
  EXPECT_EQ(e->kind, Error::Kind::UnknownName);
  EXPECT_EQ(e->name, "nowhere");
}

TEST(Capabilities, UnusedNamesInWrittenOrder) {
  Capabilities c = readCaps(documentText("capabilities/sixty-four.json"));
  Document d = readDoc(docText(
      kLaneA, R"("zeta": {"euclid": [5, 4]}, "alpha": {"ref": "missing"})",
      play("a", R"({"euclid": [3, 8]})")));
  auto r = groovespec::check(d, c);
  const auto* e = std::get_if<Error>(&r);
  ASSERT_NE(e, nullptr);
  EXPECT_EQ(e->kind, Error::Kind::InvalidArgument);
}

TEST(Capabilities, RefUsedTwiceInOneStatementIsReportedOnce) {
  Capabilities c = readCaps(caps(R"(["union"])"));
  Document d = readDoc(docText(
      kLaneA, R"("x": {"euclid": [3, 8]})",
      play("a", R"({"union": [{"ref": "x"}, {"ref": "x"}]})")));
  EXPECT_EQ(expectList(groovespec::check(d, c)),
            (std::vector<Missing>{op(0, "a", "ref"), op(0, "a", "euclid")}));
}

TEST(Capabilities, UnusedNamedPatternOperatorsAreNotReported) {
  Capabilities c = readCaps(caps(R"(["euclid"])"));
  Document d = readDoc(docText(kLaneA, R"("spare": {"cells": [3, 3, 2]})",
                               play("a", R"({"euclid": [3, 8]})")));
  EXPECT_TRUE(expectList(groovespec::check(d, c)).empty());
}

TEST(Capabilities, UnusedNamedPatternBeyondMaxPeriodIsNotReported) {
  Capabilities c = readCaps(documentText("capabilities/sixty-four.json"));
  Document d = readDoc(docText(kLaneA, R"("long": {"fixed": [0], "steps": 77})",
                               play("a", R"({"euclid": [3, 8]})")));
  EXPECT_TRUE(expectList(groovespec::check(d, c)).empty());
}

TEST(Capabilities, UnusedCycleNamesTheNameMetAgainNotThePatternEvaluated) {
  // Design 3.1: the pattern being evaluated is on the path only when a ref to it
  // is read, so for an unused p -> q -> p the name is q, as perform reports it.
  Capabilities c = readCaps(caps(kAllOperators));
  Document d = readDoc(docText(kLaneA, R"("p": {"ref": "q"}, "q": {"ref": "p"})",
                               play("a", R"({"euclid": [3, 8]})")));
  const auto r = groovespec::check(d, c);
  const auto* e = std::get_if<Error>(&r);
  ASSERT_NE(e, nullptr);
  EXPECT_EQ(e->kind, Error::Kind::CircularName);
  EXPECT_EQ(e->name, "q");
}

TEST(Capabilities, ReadsDeclaration) {
  Capabilities c = readCaps(documentText("capabilities/design-example.json"));
  EXPECT_EQ(c.operators, (std::set<std::string>{"euclid", "fixed", "rotate"}));
  EXPECT_TRUE(c.accent);
  EXPECT_EQ(c.maxLanes, std::optional<std::int64_t>(8));
  EXPECT_EQ(c.maxPeriod, std::optional<std::int64_t>(64));
  ASSERT_TRUE(c.pulses.has_value());
  EXPECT_EQ(*c.pulses, (std::vector<Pulse>{Pulse{1, 16}, Pulse{1, 8}}));

  Capabilities bare = readCaps(R"({"capabilitiesVersion": 1, "operators": []})");
  EXPECT_TRUE(bare.operators.empty());
  EXPECT_TRUE(bare.accent);
  EXPECT_EQ(bare.accentLevels, 1);
  EXPECT_EQ(readCaps(R"({"capabilitiesVersion": 2, "operators": [], "accentLevels": 3})").accentLevels, 3);
  EXPECT_FALSE(bare.arrangement);
  EXPECT_TRUE(readCaps(R"({"capabilitiesVersion": 2, "operators": [], "arrangement": true})").arrangement);
  EXPECT_TRUE(bare.processes.empty());
  EXPECT_EQ(readCaps(R"({"capabilitiesVersion": 3, "operators": [], "processes": ["break"]})").processes,
            (std::set<std::string>{"break"}));
  const Capabilities held = readCaps(
      R"({"capabilitiesVersion": 3, "operators": [], "maxPassages": 8, "maxEntries": 64})");
  EXPECT_EQ(held.maxPassages, std::optional<std::int64_t>(8));
  EXPECT_EQ(held.maxEntries, std::optional<std::int64_t>(64));
  EXPECT_FALSE(bare.maxPassages.has_value());
  EXPECT_FALSE(bare.maxEntries.has_value());
  EXPECT_FALSE(bare.maxLanes.has_value());
  EXPECT_FALSE(bare.maxPeriod.has_value());
  EXPECT_FALSE(bare.pulses.has_value());

  EXPECT_FALSE(bare.movingKeep);
  EXPECT_FALSE(bare.grid);
  EXPECT_TRUE(readCaps(R"({"capabilitiesVersion": 7, "operators": [], "movingKeep": true})").movingKeep);
  EXPECT_TRUE(readCaps(R"({"capabilitiesVersion": 7, "operators": [], "grid": true})").grid);

  Capabilities reduced = readCaps(caps("[]", R"("pulses": ["2/32"])"));
  EXPECT_EQ(*reduced.pulses, (std::vector<Pulse>{Pulse{1, 16}}));
}

TEST(Capabilities, DeclarationRefusals) {
  const std::vector<std::string> refused = {
      "not json",
      "[]",
      R"({"operators": []})",
      R"({"capabilitiesVersion": 8, "operators": []})",
      R"({"capabilitiesVersion": 6, "operators": ["moduli"]})",
      R"({"capabilitiesVersion": 6, "operators": [], "maxChanges": 1})",
      R"({"capabilitiesVersion": 7, "operators": [], "maxChanges": -1})",
      R"({"capabilitiesVersion": 6, "operators": [], "movingKeep": true})",
      R"({"capabilitiesVersion": 6, "operators": [], "grid": false})",
      R"({"capabilitiesVersion": 7, "operators": [], "movingKeep": 1})",
      R"({"capabilitiesVersion": 7, "operators": [], "grid": "true"})",
      R"({"capabilitiesVersion": 7, "operators": [], "maxChanges": "1"})",
      R"({"capabilitiesVersion": 5, "operators": [], "pitch": {"units": [], "range": [0, 0], "notes": ["C0", "G9"]}})",
      R"({"capabilitiesVersion": 5, "operators": [], "pitch": {"units": []}})",
      R"({"capabilitiesVersion": 6, "operators": [], "pitch": []})",
      R"({"capabilitiesVersion": 6, "operators": [], "pitch": {"units": null}})",
      R"({"capabilitiesVersion": 6, "operators": [], "pitch": {"range": null}})",
      R"({"capabilitiesVersion": 6, "operators": [], "pitch": {"notes": "C0"}})",
      R"({"capabilitiesVersion": 6, "operators": [], "pitch": {"notes": ["C0"]}})",
      R"({"capabilitiesVersion": 6, "operators": [], "pitch": {"notes": ["C0", "D0", "E0"]}})",
      R"({"capabilitiesVersion": 6, "operators": [], "pitch": {"notes": [0, 127]}})",
      R"({"capabilitiesVersion": 6, "operators": [], "pitch": {"notes": ["C0", "C10"]}})",
      R"({"capabilitiesVersion": 6, "operators": [], "pitch": {"notes": ["C4", "Cb4"]}})",
      R"({"capabilitiesVersion": 3, "operators": [], "maxVoices": 2})",
      R"({"capabilitiesVersion": 4, "operators": [], "maxVoices": 0})",
      R"({"capabilitiesVersion": 4, "operators": [], "maxVoices": "2"})",
      R"({"capabilitiesVersion": 4, "operators": [], "maxVoices": null})",
      R"({"capabilitiesVersion": 3, "operators": [], "pitch": {"units": [], "range": [0, 0]}})",
      R"({"capabilitiesVersion": 4, "operators": [], "pitch": null})",
      R"({"capabilitiesVersion": 4, "operators": [], "pitch": {}})",
      R"({"capabilitiesVersion": 4, "operators": [], "pitch": {"units": []}})",
      R"({"capabilitiesVersion": 4, "operators": [], "pitch": {"range": [0, 0]}})",
      R"({"capabilitiesVersion": 4, "operators": [], "pitch": {"units": [], "range": [0, 0], "base": 1}})",
      R"({"capabilitiesVersion": 4, "operators": [], "pitch": {"units": "1/12 octave", "range": [0, 0]}})",
      R"({"capabilitiesVersion": 4, "operators": [], "pitch": {"units": ["1/12"], "range": [0, 0]}})",
      R"({"capabilitiesVersion": 4, "operators": [], "pitch": {"units": [12], "range": [0, 0]}})",
      R"({"capabilitiesVersion": 4, "operators": [], "pitch": {"units": [], "range": [1, 2]}})",
      R"({"capabilitiesVersion": 4, "operators": [], "pitch": {"units": [], "range": [-2, -1]}})",
      R"({"capabilitiesVersion": 4, "operators": [], "pitch": {"units": [], "range": [0]}})",
      R"({"capabilitiesVersion": 4, "operators": [], "pitch": {"units": [], "range": [0, "1"]}})",
      R"({"capabilitiesVersion": 1, "operators": [], "accentLevels": 1})",
      R"({"capabilitiesVersion": 2, "operators": [], "accentLevels": 0})",
      R"({"capabilitiesVersion": 2, "operators": [], "accentLevels": "2"})",
      R"({"capabilitiesVersion": 1, "operators": [], "arrangement": true})",
      R"({"capabilitiesVersion": 2, "operators": [], "arrangement": 1})",
      R"({"capabilitiesVersion": 2, "operators": [], "processes": []})",
      R"({"capabilitiesVersion": 3, "operators": [], "processes": "break"})",
      R"({"capabilitiesVersion": 3, "operators": [], "processes": [1]})",
      R"({"capabilitiesVersion": 3, "operators": [], "processes": ["transition"]})",
      R"({"capabilitiesVersion": 3, "operators": [], "processes": ["break", "break"]})",
      R"({"capabilitiesVersion": 1, "operators": [], "maxPassages": 8})",
      R"({"capabilitiesVersion": 2, "operators": [], "maxPassages": 8})",
      R"({"capabilitiesVersion": 2, "operators": [], "maxEntries": 8})",
      R"({"capabilitiesVersion": 3, "operators": [], "maxPassages": 0})",
      R"({"capabilitiesVersion": 3, "operators": [], "maxPassages": "8"})",
      R"({"capabilitiesVersion": 3, "operators": [], "maxEntries": -1})",
      R"({"capabilitiesVersion": 3, "operators": [], "maxEntries": null})",
      R"({"capabilitiesVersion": 4, "operators": [], "laws": []})",
      R"({"capabilitiesVersion": 5, "operators": [], "laws": "keep"})",
      R"({"capabilitiesVersion": 5, "operators": [], "laws": ["density"]})",
      R"({"capabilitiesVersion": 5, "operators": [], "laws": ["keep", "keep"]})",
      R"({"capabilitiesVersion": "1", "operators": []})",
      R"({"capabilitiesVersion": 1})",
      R"({"capabilitiesVersion": 1, "operators": "euclid"})",
      R"({"capabilitiesVersion": 1, "operators": ["spin"]})",
      R"({"capabilitiesVersion": 1, "operators": ["euclid", "euclid"]})",
      R"({"capabilitiesVersion": 1, "operators": [], "accent": "yes"})",
      R"({"capabilitiesVersion": 1, "operators": [], "maxLanes": 0})",
      R"({"capabilitiesVersion": 1, "operators": [], "maxLanes": -1})",
      R"({"capabilitiesVersion": 1, "operators": [], "maxPeriod": 0})",
      R"({"capabilitiesVersion": 1, "operators": [], "maxPeriod": 1.5})",
      R"({"capabilitiesVersion": 1, "operators": [], "pulses": ["1/0"]})",
      R"({"capabilitiesVersion": 1, "operators": [], "pulses": "1/16"})",
      R"({"capabilitiesVersion": 1, "operators": [], "colour": "red"})",
  };
  for (const auto& text : refused) {
    auto r = groovespec::readCapabilities(text);
    const auto* e = std::get_if<Error>(&r);
    ASSERT_NE(e, nullptr) << text;
    EXPECT_EQ(e->kind, Error::Kind::InvalidArgument) << text;
  }
}

TEST(Capabilities, ReadsAndDescribesTheNotesAnEnginePlays) {
  const auto pitchOf = [](const std::string& pitch) {
    auto r = groovespec::readCapabilities(R"({"capabilitiesVersion": 6, "operators": [], "pitch": )" + pitch + "}");
    const auto* caps = std::get_if<Capabilities>(&r);
    EXPECT_TRUE(caps && caps->pitch) << pitch;
    return caps && caps->pitch ? *caps->pitch : Tunable{};
  };
  const Tunable every = pitchOf("{}");
  EXPECT_TRUE(every.anyUnit);
  EXPECT_EQ(every.low, INT64_MIN);
  EXPECT_EQ(every.high, INT64_MAX);
  EXPECT_FALSE(every.notes);
  const Tunable some = pitchOf(R"({"units": [], "range": [-1, 2], "notes": ["C4", "B#3"]})");
  EXPECT_FALSE(some.anyUnit);
  EXPECT_EQ(some.low, -1);
  EXPECT_EQ(some.high, 2);
  EXPECT_EQ(some.notes, std::pair(0, 0));
  EXPECT_EQ(pitchOf(R"({"notes": ["C0", "B9"]})").notes, std::pair(-48, 71));
  EXPECT_EQ(groovespec::describe(Missing{0, "cello", "pitch-origin", "", 0, 0}),
            "lane 'cello' plays notes, counted from an origin, which this engine does not support");
}

TEST(Capabilities, FindsTheFurthestStepOfAnyUnit) {
  // Beyond the engine's notes on both sides, in units whose parts are the greatest there are.
  const auto lacks = [](Pulse unit, std::int64_t low, std::int64_t high) {
    groovespec::Document doc;
    groovespec::Lane lane{"cello", Pulse{1, 16}, {}};
    lane.tuning = groovespec::Tuning{unit, low, high, 0};
    doc.lanes = {lane};
    doc.plays.push_back(groovespec::Play{0, "cello", groovespec::Pattern::residue(1, {0}), {}});
    Capabilities engine;
    engine.operators = {"residue"};
    engine.pitch = Tunable{{}, 0, 0, true, std::pair(-7, 5)};
    std::string out;
    const auto missing = groovespec::check(doc, engine);
    for (const Missing& m : std::get<std::vector<Missing>>(missing)) out += std::to_string(m.needs) + ">" + std::to_string(m.limit) + " ";
    return out;
  };
  constexpr std::int64_t kMost = INT64_MAX;
  EXPECT_EQ(lacks(Pulse{1, 12}, -8, 6), "-8>-7 6>5 ");
  EXPECT_EQ(lacks(Pulse{1, 12}, -7, 5), "");
  EXPECT_EQ(lacks(Pulse{5, 12}, -9, 9), "-9>-1 9>1 ");
  EXPECT_EQ(lacks(Pulse{5, 144}, -9, 13), "13>12 ");
  EXPECT_EQ(lacks(Pulse{5, 144}, -17, 12), "-17>-16 ");
  EXPECT_EQ(lacks(Pulse{kMost, 1}, -1, 1), "-1>0 1>0 ");
  // 7 semitones are 7/12 of an octave, and kMost is 7 modulo 12.
  EXPECT_EQ(lacks(Pulse{1, kMost}, -kMost, kMost),
            std::to_string(-kMost) + ">" + std::to_string(-(kMost / 12 * 7 + 4)) + " " + std::to_string(kMost) + ">" + std::to_string(kMost / 12 * 5 + 2) + " ");
}

TEST(Capabilities, ReadsAndDescribesTheKindsOfLaw) {
  auto r = groovespec::readCapabilities(R"({"capabilitiesVersion": 5, "operators": [], "laws": ["pitch", "keep", "voice"]})");
  const auto* caps = std::get_if<Capabilities>(&r);
  ASSERT_NE(caps, nullptr);
  EXPECT_EQ(caps->laws, (std::set<std::string>{"keep", "pitch", "voice"}));
  EXPECT_EQ(groovespec::describe(Missing{2, "hat", "law", "keep", 0, 0}),
            "lane 'hat' has a law of the kind 'keep', which this engine does not support");
}

TEST(Capabilities, DescribesTheLimitsOnAnArrangement) {
  EXPECT_EQ(groovespec::describe(Missing{std::nullopt, "", "passages", "", 9, 8}),
            "the document has 9 passages; this engine's limit is 8");
  EXPECT_EQ(groovespec::describe(Missing{std::nullopt, "", "entries", "", 65, 64}),
            "the document's arrangement has 65 entries; this engine's limit is 64");
}

}  // namespace
