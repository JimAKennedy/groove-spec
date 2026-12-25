// SPDX-License-Identifier: Apache-2.0
#include <gtest/gtest.h>

#include <groovespec/document.h>

#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "documents.h"

namespace {

using groovespec::Document;
using groovespec::Pattern;
using groovespec::Problem;
using groovespec::Pulse;
using groovespec::testing::documentsIn;
using groovespec::testing::documentText;

const Document& expectDocument(const std::variant<Document, std::vector<Problem>>& r) {
  static const Document none;
  const auto* doc = std::get_if<Document>(&r);
  if (!doc) {
    ADD_FAILURE() << "refused: " << std::get<std::vector<Problem>>(r).front().reason;
    return none;
  }
  return *doc;
}

const Problem& onlyProblem(const std::variant<Document, std::vector<Problem>>& r) {
  static const Problem none;
  const auto* problems = std::get_if<std::vector<Problem>>(&r);
  if (!problems || problems->size() != 1) {
    ADD_FAILURE() << "expected exactly one problem";
    return none;
  }
  EXPECT_EQ(problems->front().kind, Problem::Kind::Malformed);
  return problems->front();
}

TEST(Read, SectionFourExample) {
  auto r = groovespec::read(documentText("valid/section-4.json"));
  const Document& d = expectDocument(r);
  ASSERT_EQ(d.lanes.size(), 2u);
  EXPECT_EQ(d.lanes[0].name, "kick");
  EXPECT_EQ(d.lanes[0].pulse, (Pulse{1, 16}));
  EXPECT_EQ(d.lanes[0].stratum, std::optional<std::string>("low"));
  EXPECT_EQ(d.lanes[1].name, "snare");
  EXPECT_EQ(d.lanes[1].pulse, (Pulse{1, 16}));
  EXPECT_EQ(d.lanes[1].stratum, std::optional<std::string>("mid"));
  ASSERT_EQ(d.patterns.size(), 1u);
  EXPECT_EQ(d.patterns.at("backbeat"), Pattern::fixed({4, 12}, 16));
  EXPECT_EQ(d.patternOrder, std::vector<std::string>({"backbeat"}));
  ASSERT_EQ(d.plays.size(), 2u);
  EXPECT_EQ(d.plays[0].statement, 0u);
  EXPECT_EQ(d.plays[0].lane, "kick");
  EXPECT_EQ(d.plays[0].pattern, Pattern::euclid(4, 16));
  ASSERT_EQ(d.plays[0].accents.size(), 1u);
  EXPECT_EQ(d.plays[0].accents.at(0).pattern.value(), Pattern::residue(16, {0}));
  EXPECT_EQ(d.plays[1].statement, 1u);
  EXPECT_EQ(d.plays[1].lane, "snare");
  EXPECT_EQ(d.plays[1].pattern, Pattern::ref("backbeat"));
  EXPECT_TRUE(d.plays[1].accents.empty());
}

TEST(Pulse, PerLane) {
  auto r = groovespec::read(documentText("valid/pulse-per-lane.json"));
  const Document& d = expectDocument(r);
  ASSERT_EQ(d.lanes.size(), 3u);
  EXPECT_EQ(d.lanes[0].name, "kick");
  EXPECT_EQ(d.lanes[1].name, "clave");
  EXPECT_EQ(d.lanes[2].name, "hat");
  EXPECT_EQ(d.lanes[0].pulse, (Pulse{1, 16}));
  EXPECT_EQ(d.lanes[1].pulse, (Pulse{1, 12}));
  EXPECT_EQ(d.lanes[2].pulse, (Pulse{1, 16}));  // reduced from "2/32"
  EXPECT_NE(d.lanes[0].pulse, d.lanes[1].pulse);
}

TEST(Read, EveryOperator) {
  auto r = groovespec::read(documentText("valid/every-operator.json"));
  const Document& d = expectDocument(r);
  Pattern zeta = Pattern::unite(
      {Pattern::intersect({Pattern::residue(4, {0}), Pattern::residue(3, {0, 2})}),
       Pattern::residue(6, {5})});
  Pattern alpha = Pattern::complement(Pattern::ref("zeta"));
  ASSERT_EQ(d.plays.size(), 5u);
  EXPECT_EQ(d.plays[0].pattern, Pattern::euclid(5, 16));
  EXPECT_EQ(d.plays[0].accents.at(0).pattern.value(), Pattern::residue(16, {0}));
  EXPECT_EQ(d.plays[1].pattern, Pattern::fixed({4, 12}, 16));
  EXPECT_EQ(d.plays[2].pattern, Pattern::ref("alpha"));
  EXPECT_EQ(d.plays[2].accents.at(0).pattern.value(), Pattern::cells({3, 3, 2}));
  EXPECT_EQ(d.plays[3].pattern, Pattern::rotate(Pattern::cells({3, 3, 4, 2}), -1));
  EXPECT_EQ(d.plays[4].pattern, Pattern::ref("zeta"));
  for (std::size_t i = 0; i < d.plays.size(); ++i) EXPECT_EQ(d.plays[i].statement, i);
  ASSERT_EQ(d.patterns.size(), 2u);
  EXPECT_EQ(d.patterns.at("zeta"), zeta);
  EXPECT_EQ(d.patterns.at("alpha"), alpha);
  EXPECT_EQ(d.patternOrder, std::vector<std::string>({"zeta", "alpha"}));
}

TEST(Read, SilenceIsADocument) {
  auto r = groovespec::read(documentText("valid/silence.json"));
  const Document& d = expectDocument(r);
  EXPECT_TRUE(d.lanes.empty());
  EXPECT_TRUE(d.patterns.empty());
  EXPECT_TRUE(d.plays.empty());
}

TEST(Read, TextIsKeptAsWritten) {
  const auto result = groovespec::read(R"({"schemaVersion": 4, "title": "Caf\u00e9", "comment": "",
    "ensemble": {"lanes": {"kick": {"pulse": "1/16", "comment": "short"}, "hat": {"pulse": "1/16"}}},
    "passages": {"A": {"comment": "all of it", "statements": []}},
    "arrangement": [{"passage": "A", "pulses": 1, "of": "kick"}]})");
  const auto* doc = std::get_if<groovespec::Document>(&result);
  ASSERT_TRUE(doc);
  EXPECT_EQ(doc->title, "Caf\xC3\xA9");
  EXPECT_EQ(doc->comment, "");
  EXPECT_EQ(doc->lanes[0].comment, "short");
  EXPECT_EQ(doc->lanes[1].comment, std::nullopt);
  EXPECT_EQ(doc->passages[0].comment, "all of it");
}

TEST(Read, FirstFaultInReadingOrder) {
  {
    // ensemble is read before statements, wherever each is written.
    auto r = groovespec::read(
        R"({"statements": [{"play": {"lane": "cowbell", "pattern": {"euclid": [1, 4]}}}], )"
        R"("schemaVersion": 1, "ensemble": {"lanes": {"kick": {"pulse": "1/0"}}}})");
    EXPECT_EQ(onlyProblem(r).pointer, std::optional<std::string>("/ensemble/lanes/kick/pulse"));
  }
  {
    // keys come before values
    auto r = groovespec::read(
        R"({"schemaVersion": 1, "ensemble": {"lanes": {"kick": )"
        R"({"stratum": "loud", "colour": "red", "pulse": "1/16"}}}, "statements": []})");
    EXPECT_EQ(onlyProblem(r).pointer,
              std::optional<std::string>("/ensemble/lanes/kick/colour"));
  }
  {
    // keys not allowed come before keys missing
    auto r = groovespec::read(
        R"({"schemaVersion": 1, "ensemble": {"lanes": {"kick": {"colour": "red"}}}, )"
        R"("statements": []})");
    EXPECT_EQ(onlyProblem(r).pointer,
              std::optional<std::string>("/ensemble/lanes/kick/colour"));
  }
  {
    // schemaVersion is checked before anything else
    auto r = groovespec::read(
        R"({"ensemble": {"lanes": {}}, "statements": [], "colour": 1})");
    EXPECT_EQ(onlyProblem(r).pointer, std::optional<std::string>(""));
  }
}

TEST(Read, DoesNotEvaluate) {
  auto r = groovespec::read(
      R"({"schemaVersion": 1, "ensemble": {"lanes": {"kick": {"pulse": "1/16"}}},)"
      R"( "patterns": {"bad": {"euclid": [5, 4]}},)"
      R"( "statements": [{"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}]})");
  const Document& d = expectDocument(r);
  ASSERT_EQ(d.patterns.count("bad"), 1u);
  EXPECT_EQ(d.patterns.at("bad"), Pattern::euclid(5, 4));
}

TEST(Corpus, ValidDocumentsRead) {
  auto names = documentsIn("valid");
  EXPECT_GE(names.size(), 5u);
  for (const auto& name : names) {
    SCOPED_TRACE(name);
    auto r = groovespec::read(documentText(name));
    expectDocument(r);
  }
}

TEST(Corpus, MalformedDocumentsAreRefused) {
  auto names = documentsIn("malformed");
  EXPECT_GE(names.size(), 16u);
  for (const auto& name : names) {
    SCOPED_TRACE(name);
    auto r = groovespec::read(documentText(name));
    onlyProblem(r);
  }
}

TEST(Corpus, UnsupportedDocumentsAreUnsupported) {
  auto names = documentsIn("unsupported");
  EXPECT_GE(names.size(), 2u);
  for (const auto& name : names) {
    SCOPED_TRACE(name);
    auto r = groovespec::read(documentText(name));
    const auto* problems = std::get_if<std::vector<Problem>>(&r);
    ASSERT_NE(problems, nullptr);
    EXPECT_FALSE(problems->empty());
    for (const Problem& p : *problems) EXPECT_EQ(p.kind, Problem::Kind::Unsupported);
  }
}

}  // namespace
