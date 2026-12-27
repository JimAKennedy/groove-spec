// SPDX-License-Identifier: Apache-2.0
#include <gtest/gtest.h>

#include <groovespec/perform.h>

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace {

using groovespec::Capabilities;
using groovespec::Limits;
using groovespec::Performance;
using groovespec::Refusal;

const char* kExample = R"({
  "schemaVersion": 1,
  "ensemble": {
    "lanes": {
      "kick":  {"pulse": "1/16", "stratum": "low"},
      "snare": {"pulse": "1/16", "stratum": "mid"}
    }
  },
  "patterns": {
    "backbeat": {"fixed": [4, 12], "steps": 16}
  },
  "statements": [
    {"play": {"lane": "kick",  "pattern": {"euclid": [4, 16]}, "accent": {"residue": [16, [0]]}}},
    {"play": {"lane": "snare", "pattern": {"ref": "backbeat"}}}
  ]
})";

const char* kLanesAB = R"("a": {"pulse": "1/16"}, "b": {"pulse": "1/16"})";

// A document with lane a (or the given lanes, all of which must be played), the given patterns object and statements.
std::string doc(const std::string& patterns, const std::string& statements,
                const std::string& lanes = R"("a": {"pulse": "1/16"})") {
  return R"({"schemaVersion": 1, "ensemble": {"lanes": {)" + lanes + R"(}}, "patterns": )" +
         patterns + R"(, "statements": )" + statements + "}";
}

std::string playA(const std::string& pattern, const std::string& accent = "") {
  return R"({"play": {"lane": "a", "pattern": )" + pattern +
         (accent.empty() ? "" : R"(, "accent": )" + accent) + "}}";
}

// Only the lanes a statement list names are played; unplayed lanes are still
// declared, which is fine for these cases.
std::vector<Refusal> refusals(const std::string& text,
                              const std::optional<Capabilities>& caps = {},
                              Limits limits = {}) {
  auto r = groovespec::perform(text, caps, limits);
  const auto* v = std::get_if<std::vector<Refusal>>(&r);
  if (!v) {
    ADD_FAILURE() << "performed, expected refusals";
    return {};
  }
  return *v;
}

Capabilities caps(const std::string& text) {
  auto r = groovespec::readCapabilities(text);
  const auto* c = std::get_if<Capabilities>(&r);
  if (!c) {
    ADD_FAILURE() << "declaration refused";
    return {};
  }
  return *c;
}

}  // namespace

TEST(Perform, ReturnsEveryLane) {
  auto r = groovespec::perform(kExample);
  const auto* p = std::get_if<Performance>(&r);
  ASSERT_NE(p, nullptr);
  ASSERT_EQ(p->lanes.size(), 2u);
  EXPECT_EQ(p->lanes[0].name, "kick");
  const auto& kick = p->lanes[0].hits;
  EXPECT_EQ(kick.onsets.period, 16);
  EXPECT_EQ(kick.onsets.pulses, (std::vector<std::int64_t>{0, 4, 8, 12}));
  EXPECT_EQ(kick.levels, (std::vector<std::int32_t>{1, 0, 0, 0}));
  EXPECT_EQ(p->lanes[1].name, "snare");
  const auto& snare = p->lanes[1].hits;
  EXPECT_EQ(snare.onsets.period, 16);
  EXPECT_EQ(snare.onsets.pulses, (std::vector<std::int64_t>{4, 12}));
  EXPECT_EQ(snare.levels, (std::vector<std::int32_t>{0, 0}));
}

TEST(Perform, ReadRefusalsKeepTheirLocation) {
  auto a = refusals(R"({"schemaVersion": "1"})");
  ASSERT_EQ(a.size(), 1u);
  EXPECT_EQ(a[0].kind, "malformed");
  EXPECT_EQ(a[0].pointer, std::optional<std::string>("/schemaVersion"));
  EXPECT_EQ(a[0].line, 1u);
  EXPECT_EQ(a[0].column, 19u);

  auto b = refusals("{");
  ASSERT_EQ(b.size(), 1u);
  EXPECT_EQ(b[0].kind, "malformed");
  EXPECT_FALSE(b[0].pointer.has_value());
  EXPECT_EQ(b[0].line, 1u);
  EXPECT_EQ(b[0].column, 2u);

  std::string text = kExample;
  const std::string marker = "\"schemaVersion\": 1,";
  text.insert(text.find(marker) + marker.size(), " \"style\": {},");
  auto c = refusals(text);
  ASSERT_EQ(c.size(), 1u);
  EXPECT_EQ(c[0].kind, "unsupported");
  EXPECT_EQ(c[0].pointer, std::optional<std::string>("/style"));
  EXPECT_EQ(c[0].construct, "style");
}

TEST(Perform, HitsBeforeAccent) {
  auto r = refusals(doc("{}", "[" + playA(R"({"ref": "nope"})", R"({"euclid": [5, 4]})") + "]"));
  ASSERT_EQ(r.size(), 1u);
  EXPECT_EQ(r[0].kind, "unknown-name");
  EXPECT_EQ(r[0].pointer, std::optional<std::string>("/statements/0/play/pattern"));
  EXPECT_EQ(r[0].name, "nope");
}

TEST(Perform, AccentIsLocated) {
  auto r = refusals(doc("{}", "[" + playA(R"({"euclid": [4, 16]})", R"({"euclid": [5, 4]})") + "]"));
  ASSERT_EQ(r.size(), 1u);
  EXPECT_EQ(r[0].kind, "invalid-argument");
  EXPECT_EQ(r[0].pointer, std::optional<std::string>("/statements/0/play/accent"));
}

TEST(Perform, StatementsInOrder) {
  const std::string second = R"({"play": {"lane": "b", "pattern": {"ref": "nope"}}})";
  auto r = refusals(doc(
      "{}", "[" + playA(R"({"euclid": [4, 16]})", R"({"euclid": [5, 4]})") + ", " + second + "]",
      kLanesAB));
  ASSERT_EQ(r.size(), 1u);
  EXPECT_EQ(r[0].kind, "invalid-argument");
  EXPECT_EQ(r[0].pointer, std::optional<std::string>("/statements/0/play/accent"));
}

TEST(Perform, UsedNameLocatedAtStatement) {
  auto r = refusals(doc(R"({"bad": {"euclid": [5, 4]}})", "[" + playA(R"({"ref": "bad"})") + "]"));
  ASSERT_EQ(r.size(), 1u);
  EXPECT_EQ(r[0].kind, "invalid-argument");
  EXPECT_EQ(r[0].pointer, std::optional<std::string>("/statements/0/play/pattern"));
}

TEST(Perform, UnusedNamesInWrittenOrder) {
  auto r = refusals(doc(R"({"zeta": {"ref": "nope"}, "alpha": {"euclid": [5, 4]}})",
                        "[" + playA(R"({"euclid": [4, 16]})") + "]"));
  ASSERT_EQ(r.size(), 1u);
  EXPECT_EQ(r[0].kind, "unknown-name");
  EXPECT_EQ(r[0].pointer, std::optional<std::string>("/patterns/zeta"));
  EXPECT_EQ(r[0].name, "nope");
}

TEST(Perform, UnusedLocatedWhereEvaluationStarts) {
  const std::string play = R"({"play": {"lane": "x", "pattern": {"euclid": [4, 16]}}})";
  auto r = refusals(doc(R"({"a": {"complement": {"ref": "b"}}, "b": {"euclid": [5, 4]}})",
                        "[" + play + "]", R"("x": {"pulse": "1/16"})"));
  ASSERT_EQ(r.size(), 1u);
  EXPECT_EQ(r[0].kind, "invalid-argument");
  EXPECT_EQ(r[0].pointer, std::optional<std::string>("/patterns/a"));
}

TEST(Perform, LanePeriodTooLong) {
  auto r = refusals(
      doc("{}", "[" + playA(R"({"euclid": [1, 11]})", R"({"euclid": [1, 13]})") + "]"), {},
      Limits{100});
  ASSERT_EQ(r.size(), 1u);
  EXPECT_EQ(r[0].kind, "period-too-long");
  EXPECT_EQ(r[0].pointer, std::optional<std::string>("/statements/0/play"));
  EXPECT_EQ(r[0].needs, 143);
  EXPECT_EQ(r[0].limit, 100);
}

TEST(Perform, UnusedPeriodTooLong) {
  auto r = refusals(doc(R"({"long": {"euclid": [1, 101]}})",
                        "[" + playA(R"({"euclid": [4, 16]})") + "]"),
                    {}, Limits{100});
  ASSERT_EQ(r.size(), 1u);
  EXPECT_EQ(r[0].kind, "period-too-long");
  EXPECT_EQ(r[0].pointer, std::optional<std::string>("/patterns/long"));
  EXPECT_EQ(r[0].needs, 101);
  EXPECT_EQ(r[0].limit, 100);
}

TEST(Perform, EvaluationBeforeCapabilities) {
  auto r = refusals(doc("{}", "[" + playA(R"({"euclid": [5, 4]})") + "]"),
                    caps(R"({"capabilitiesVersion": 1, "operators": []})"));
  ASSERT_EQ(r.size(), 1u);
  EXPECT_EQ(r[0].kind, "invalid-argument");
  EXPECT_EQ(r[0].pointer, std::optional<std::string>("/statements/0/play/pattern"));
}

TEST(Perform, MissingCapabilities) {
  const std::string second = R"({"play": {"lane": "b", "pattern": {"euclid": [4, 16]}}})";
  const std::string text =
      doc("{}", "[" + playA(R"({"euclid": [4, 16]})", R"({"residue": [16, [0]]})") + ", " + second +
                   "]",
          kLanesAB);
  auto r = refusals(text, caps(R"({"capabilitiesVersion": 1, "operators": ["euclid"],
                                   "accent": false, "maxLanes": 1})"));
  ASSERT_EQ(r.size(), 3u);
  for (const auto& m : r) {
    EXPECT_EQ(m.kind, "missing-capability");
    EXPECT_FALSE(m.pointer.has_value());
  }
  EXPECT_FALSE(r[0].statement.has_value());
  EXPECT_EQ(r[0].lane, "");
  EXPECT_EQ(r[0].unsupported, "lanes");
  EXPECT_EQ(r[0].name, "");
  EXPECT_EQ(r[0].needs, 2);
  EXPECT_EQ(r[0].limit, 1);
  EXPECT_EQ(r[1].statement, std::optional<std::size_t>(0));
  EXPECT_EQ(r[1].lane, "a");
  EXPECT_EQ(r[1].unsupported, "operator");
  EXPECT_EQ(r[1].name, "residue");
  EXPECT_EQ(r[1].needs, 0);
  EXPECT_EQ(r[1].limit, 0);
  EXPECT_EQ(r[2].statement, std::optional<std::size_t>(0));
  EXPECT_EQ(r[2].lane, "a");
  EXPECT_EQ(r[2].unsupported, "accent");
  EXPECT_EQ(r[2].name, "");
  EXPECT_EQ(r[2].needs, 0);
  EXPECT_EQ(r[2].limit, 0);
}

TEST(Perform, CapabilitiesSatisfied) {
  auto r = groovespec::perform(
      kExample,
      caps(R"({"capabilitiesVersion": 1, "operators": ["euclid", "residue", "fixed", "ref"]})"));
  const auto* p = std::get_if<Performance>(&r);
  ASSERT_NE(p, nullptr);
  EXPECT_EQ(p->lanes.size(), 2u);
  EXPECT_EQ(p->lanes[0].name, "kick");
  EXPECT_EQ(p->lanes[1].name, "snare");
}

TEST(Perform, CapabilitiesGroupedPerPlay) {
  // Each play lacks an operator and the accent: the first play's two, then the
  // second's, never both operators first.
  const std::string statements =
      R"([{"play": {"lane": "a", "pattern": {"complement": {"euclid": [4, 16]}}, "accent": {"euclid": [4, 16]}}},)"
      R"( {"play": {"lane": "b", "pattern": {"rotate": [{"euclid": [4, 16]}, 1]}, "accent": {"euclid": [4, 16]}}}])";
  auto r = refusals(doc("{}", statements, kLanesAB),
                    caps(R"({"capabilitiesVersion": 1, "operators": ["euclid"], "accent": false})"));
  ASSERT_EQ(r.size(), 4u);
  EXPECT_EQ(r[0].statement, std::optional<std::size_t>(0));
  EXPECT_EQ(r[0].unsupported, "operator");
  EXPECT_EQ(r[0].name, "complement");
  EXPECT_EQ(r[1].statement, std::optional<std::size_t>(0));
  EXPECT_EQ(r[1].unsupported, "accent");
  EXPECT_EQ(r[2].statement, std::optional<std::size_t>(1));
  EXPECT_EQ(r[2].unsupported, "operator");
  EXPECT_EQ(r[2].name, "rotate");
  EXPECT_EQ(r[3].statement, std::optional<std::size_t>(1));
  EXPECT_EQ(r[3].unsupported, "accent");
}

TEST(Perform, OperatorAccentPulsePeriodInOrder) {
  // The pattern's period is 4 as written and the accent's 6, so the lane's is 12.
  // Its hits are the odd pulses, every third of them accented: it repeats after 6,
  // which exceeds 5.
  const std::string statements =
      R"([{"play": {"lane": "a", "pattern": {"complement": {"euclid": [2, 4]}}, "accent": {"euclid": [2, 6]}}}])";
  auto r = refusals(doc("{}", statements),
                    caps(R"({"capabilitiesVersion": 1, "operators": ["euclid"], "accent": false,
                             "maxPeriod": 5, "pulses": ["1/8"]})"));
  ASSERT_EQ(r.size(), 4u);
  EXPECT_EQ(r[0].unsupported, "operator");
  EXPECT_EQ(r[0].name, "complement");
  EXPECT_EQ(r[1].unsupported, "accent");
  EXPECT_EQ(r[2].unsupported, "pulse");
  EXPECT_EQ(r[2].name, "1/16");
  EXPECT_EQ(r[2].statement, std::optional<std::size_t>(0));
  EXPECT_EQ(r[2].lane, "a");
  EXPECT_EQ(r[3].unsupported, "period");
  EXPECT_EQ(r[3].needs, 6);
  EXPECT_EQ(r[3].limit, 5);
  for (const auto& m : r) {
    EXPECT_EQ(m.kind, "missing-capability");
  }
}

TEST(Perform, UsedCycleLocatedAtStatement) {
  auto r = refusals(doc(R"({"p": {"ref": "q"}, "q": {"ref": "p"}})",
                        "[" + playA(R"({"ref": "p"})") + "]"));
  ASSERT_EQ(r.size(), 1u);
  EXPECT_EQ(r[0].kind, "circular-name");
  EXPECT_EQ(r[0].pointer, std::optional<std::string>("/statements/0/play/pattern"));
  EXPECT_EQ(r[0].name, "p");  // p, q, then p again
}

TEST(Perform, UnusedCycleLocatedAtName) {
  auto r = refusals(doc(R"({"p": {"ref": "q"}, "q": {"ref": "p"}})",
                        "[" + playA(R"({"euclid": [4, 16]})") + "]"));
  ASSERT_EQ(r.size(), 1u);
  EXPECT_EQ(r[0].kind, "circular-name");
  EXPECT_EQ(r[0].pointer, std::optional<std::string>("/patterns/p"));
  EXPECT_EQ(r[0].name, "q");  // from p's expression: q, p, then q again
}

TEST(Perform, LanesInWrittenOrderWithPulseAndStratum) {
  auto r = groovespec::perform(doc(
      "{}",
      R"([{"play": {"lane": "hat", "pattern": {"euclid": [8, 8]}}},
          {"play": {"lane": "kick", "pattern": {"euclid": [1, 4]}}},
          {"play": {"lane": "snare", "pattern": {"euclid": [2, 4]}}}])",
      R"("snare": {"pulse": "2/32", "stratum": "mid"}, "kick": {"pulse": "3/16"}, "hat": {"pulse": "1/12"})"));
  const auto* p = std::get_if<Performance>(&r);
  ASSERT_NE(p, nullptr);
  ASSERT_EQ(p->lanes.size(), 3u);
  EXPECT_EQ(p->lanes[0].name, "snare");
  EXPECT_EQ(p->lanes[0].pulse, (groovespec::Pulse{1, 16}));
  EXPECT_EQ(p->lanes[0].stratum, std::optional<std::string>("mid"));
  EXPECT_EQ(p->lanes[0].hits.onsets.pulses, (std::vector<std::int64_t>{0, 2}));
  EXPECT_EQ(p->lanes[1].name, "kick");
  EXPECT_EQ(p->lanes[1].pulse, (groovespec::Pulse{3, 16}));
  EXPECT_EQ(p->lanes[1].stratum, std::nullopt);
  EXPECT_EQ(p->lanes[1].hits.onsets.pulses, (std::vector<std::int64_t>{0}));
  EXPECT_EQ(p->lanes[2].name, "hat");
  EXPECT_EQ(p->lanes[2].pulse, (groovespec::Pulse{1, 12}));
  EXPECT_EQ(p->lanes[2].hits.onsets.pulses.size(), 8u);
}

TEST(Perform, CapabilityReasonsStandAlone) {
  const auto r = refusals(
      doc("{}",
          R"([{"play": {"lane": "b2", "pattern": {"intersect": [{"residue": [11, [0]]}, {"residue": [7, [0]]}]},
                        "accent": {"residue": [7, [0]]}}},
              {"play": {"lane": "c", "pattern": {"residue": [2, [0]]}}}])",
          R"("b2": {"pulse": "1/12"}, "c": {"pulse": "1/16"})"),
      caps(R"({"capabilitiesVersion": 1, "operators": ["residue"], "accent": false,
               "maxLanes": 1, "maxPeriod": 64, "pulses": ["1/16"]})"));
  std::vector<std::string> reasons;
  for (const Refusal& refusal : r) reasons.push_back(refusal.reason);
  EXPECT_EQ(reasons,
            (std::vector<std::string>{
                "the document has 2 lanes; this engine's limit is 1",
                "lane 'b2' uses the operator 'intersect', which this engine does not support",
                "lane 'b2' has accents, which this engine does not support",
                "lane 'b2' has a pulse of 1/12, which this engine does not support",
                "lane 'b2' needs a period of 77 pulses; this engine's limit is 64"}));
}

TEST(Perform, EvaluationRefusalsHaveLineAndColumn) {
  const auto at = [](const std::string& patterns, const std::string& pattern,
                     const std::string& accent, Limits limits = {}) {
    const auto r = refusals(
        "{\"schemaVersion\": 1, \"ensemble\": {\"lanes\": {\"a\": {\"pulse\": \"1/16\"}}},\n"
        "\"patterns\": {\n  \"p\": " + patterns + "},\n"
        "\"statements\": [\n {\"play\": {\"lane\": \"a\",\n   \"pattern\": " + pattern +
            ",\n    \"accent\": " + accent + "}}]}",
        {}, limits);
    return r.empty() ? std::string() : *r[0].pointer + " " + std::to_string(r[0].line) + ":" +
                                           std::to_string(r[0].column);
  };
  const std::string good = R"({"euclid": [3, 8]})", bad = R"({"euclid": [9, 8]})";
  EXPECT_EQ(at(good, bad, good), "/statements/0/play/pattern 6:15");
  EXPECT_EQ(at(good, good, bad), "/statements/0/play/accent 7:15");
  EXPECT_EQ(at(bad, good, good), "/patterns/p 3:8");
  // Each pattern fits, and the lane they make together does not.
  EXPECT_EQ(at(good, good, R"({"euclid": [3, 7]})", Limits{8}), "/statements/0/play 5:11");
}

TEST(Perform, TooMuchWorkIsRefusedWithItsLimit) {
  const std::string text = doc(R"({"p": {"euclid": [3, 8]}})", "[" + playA(R"({"ref": "p"})") + "]");
  // The name, the ref to it and the lane, 8 pulses each.
  EXPECT_TRUE(std::holds_alternative<Performance>(groovespec::perform(text, {}, Limits{64, 24})));
  const auto r = refusals(text, {}, Limits{64, 23});
  ASSERT_EQ(r.size(), 1u);
  EXPECT_EQ(r[0].kind, "too-much-work");
  EXPECT_EQ(r[0].limit, 23);
  EXPECT_EQ(r[0].pointer, std::optional<std::string>("/statements/0/play"));
}

namespace {

// Names each the complement of the one before, none of them played.
std::string chainText(int names) {
  std::string patterns = R"({"n0": {"euclid": [2049, 4096]})";
  for (int i = 1; i < names; ++i)
    patterns += ", \"n" + std::to_string(i) + R"(": {"complement": {"ref": "n)" +
                std::to_string(i - 1) + "\"}}";
  return doc(patterns + "}", "[" + playA(R"({"euclid": [4, 16]})") + "]");
}

}  // namespace

// Counted and not timed, so that a busy machine cannot fail it.
TEST(Perform, WorkGrowsInProportionToAChain) {
  const Capabilities all = caps(
      R"({"capabilitiesVersion": 1, "operators": ["euclid", "complement", "ref"], "maxPeriod": 64})");
  for (const int names : {1, 2, 100, 800}) {
    // The first name is one expression of 4,096 pulses, and each after it is two, a complement
    // and a ref. The lane and its pattern are 16 each. Evaluating each name from scratch would
    // make it grow with the square of the names.
    const std::int64_t work = 4096 + (names - 1) * std::int64_t{2 * 4096} + 2 * 16;
    const std::string text = chainText(names);
    EXPECT_TRUE(std::holds_alternative<Performance>(groovespec::perform(text, all, Limits{65536, work}))) << names;
    const auto r = refusals(text, all, Limits{65536, work - 1});
    ASSERT_EQ(r.size(), 1u) << names;
    EXPECT_EQ(r[0].kind, "too-much-work") << names;
  }
}

TEST(Perform, HostileChainIsRefusedByDefault) {
  std::string text = chainText(5000);
  const auto r = refusals(text);
  ASSERT_EQ(r.size(), 1u);
  EXPECT_EQ(r[0].kind, "too-much-work");
}

TEST(Perform, AccentLevelsNeededAreNamed) {
  const std::string text =
      R"({"schemaVersion": 2, "ensemble": {"lanes": {"a": {"pulse": "1/16"}}}, "statements": [)" +
      playA(R"({"euclid": [4, 16]})", R"([{"residue": [16, [0]]}, {"residue": [16, [8]]}])") + "]}";
  const auto r = refusals(text, caps(R"({"capabilitiesVersion": 1, "operators": ["euclid", "residue"]})"));
  ASSERT_EQ(r.size(), 1u);
  EXPECT_EQ(r[0].reason, "lane 'a' has 2 accent levels; this engine's limit is 1");
}
