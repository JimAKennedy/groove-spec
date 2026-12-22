// SPDX-License-Identifier: Apache-2.0
#include <gtest/gtest.h>

#include <groovespec/perform.h>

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
  const auto& kick = p->lanes.at("kick");
  EXPECT_EQ(kick.onsets.period, 16);
  EXPECT_EQ(kick.onsets.pulses, (std::vector<std::int64_t>{0, 4, 8, 12}));
  EXPECT_EQ(kick.accented, (std::vector<bool>{true, false, false, false}));
  const auto& snare = p->lanes.at("snare");
  EXPECT_EQ(snare.onsets.period, 16);
  EXPECT_EQ(snare.onsets.pulses, (std::vector<std::int64_t>{4, 12}));
  EXPECT_EQ(snare.accented, (std::vector<bool>{false, false}));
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
  EXPECT_EQ(p->lanes.count("kick"), 1u);
  EXPECT_EQ(p->lanes.count("snare"), 1u);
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
  // The pattern's period is 4 as written and 2 reduced, the accent's 6 and 3:
  // the lcm as written is 12, of the reduced periods 6, which exceeds 5.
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
