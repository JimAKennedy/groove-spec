// SPDX-License-Identifier: Apache-2.0
//
// One test per rule of the design's Malformed table (§4.2). A file case checks
// the pointer, line and column; an inline case checks the pointer.
#include <gtest/gtest.h>

#include <groovespec/document.h>

#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "documents.h"
#include "json.h"

namespace {

using groovespec::Document;
using groovespec::Problem;
using groovespec::testing::documentText;

using Result = std::variant<Document, std::vector<Problem>>;
using Pointer = std::optional<std::string>;

const std::string kBase =
    R"({"schemaVersion": 1, "ensemble": {"lanes": {"kick": {"pulse": "1/16"}}}, )"
    R"("statements": [{"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}]})";
const std::string kStatement = R"({"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}})";

// kBase with the first `from` replaced by `to`.
std::string with(const std::string& from, const std::string& to) {
  std::string s = kBase;
  auto at = s.find(from);
  EXPECT_NE(at, std::string::npos) << from;
  if (at != std::string::npos) s.replace(at, from.size(), to);
  return s;
}

// kBase with its statements replaced.
std::string withStatements(const std::string& statements) {
  return with("[" + kStatement + "]", statements);
}

// The one malformed problem of `text`.
const Problem* refused(const Result& r, const std::string& what) {
  const auto* problems = std::get_if<std::vector<Problem>>(&r);
  if (!problems || problems->size() != 1) {
    ADD_FAILURE() << what << ": expected exactly one problem";
    return nullptr;
  }
  EXPECT_EQ(problems->front().kind, Problem::Kind::Malformed) << what;
  EXPECT_FALSE(problems->front().reason.empty()) << what;
  return &problems->front();
}

void expectFile(const std::string& file, const Pointer& pointer, std::size_t line,
                std::size_t column) {
  SCOPED_TRACE(file);
  Result r = groovespec::read(documentText("malformed/" + file));
  const Problem* p = refused(r, file);
  if (!p) return;
  EXPECT_EQ(p->pointer, pointer);
  EXPECT_EQ(p->line, line);
  EXPECT_EQ(p->column, column);
}

void expectAt(const std::string& text, const Pointer& pointer) {
  SCOPED_TRACE(text);
  Result r = groovespec::read(text);
  const Problem* p = refused(r, text);
  if (!p) return;
  EXPECT_EQ(p->pointer, pointer);
}

void expectReads(const std::string& text) {
  SCOPED_TRACE(text);
  Result r = groovespec::read(text);
  EXPECT_TRUE(std::holds_alternative<Document>(r));
}

std::string nest(int levels, const std::string& leaf) {
  std::string s = leaf;
  for (int i = 1; i < levels; ++i) s = R"({"complement": )" + s + "}";
  return s;
}

const std::string kPlay = "/statements/0/play";

TEST(Malformed, TextIsJsonWithObjectRoot) {
  expectFile("not-json.json", std::nullopt, 3, 77);
  expectAt("[]", Pointer(""));
  {
    Result r = groovespec::read("[]");
    EXPECT_EQ(std::get<std::vector<Problem>>(r).front().line, 1u);
    EXPECT_EQ(std::get<std::vector<Problem>>(r).front().column, 1u);
  }
  {
    Result r = groovespec::read("");
    const Problem* p = refused(r, "empty");
    ASSERT_NE(p, nullptr);
    EXPECT_EQ(p->pointer, std::nullopt);
    EXPECT_EQ(p->line, 1u);
    EXPECT_EQ(p->column, 1u);
  }
  {
    Result r = groovespec::read(R"({"schemaVersion": 1} x)");
    const Problem* p = refused(r, "trailing");
    ASSERT_NE(p, nullptr);
    EXPECT_EQ(p->pointer, std::nullopt);
    EXPECT_EQ(p->line, 1u);
    EXPECT_EQ(p->column, 22u);
  }
}

TEST(Malformed, KeyAppearsOnce) {
  expectFile("duplicate-key.json", Pointer("/ensemble/lanes/kick"), 2, 60);
  expectAt(with(R"({"schemaVersion": 1,)", R"({"schemaVersion": 1, "schemaVersion": 1,)"),
           Pointer("/schemaVersion"));
  expectAt(with(R"("kick": {"pulse": "1/16"})",
                R"("kick": {"pulse": "1/16"}, "k\u0069ck": {"pulse": "1/8"})"),
           Pointer("/ensemble/lanes/kick"));
}

TEST(Malformed, IntegersAreExact) {
  expectFile("integer-as-float.json", Pointer("/statements/0/play/pattern/euclid/0"), 3, 66);
  expectAt(with("[4, 16]", "[4e0, 16]"), Pointer(kPlay + "/pattern/euclid/0"));
  expectAt(with(R"("schemaVersion": 1)", R"("schemaVersion": 9223372036854775808)"),
           Pointer("/schemaVersion"));
}

TEST(Malformed, SchemaVersion) {
  expectFile("schema-version-string.json", Pointer("/schemaVersion"), 1, 19);
  expectAt(with(R"("schemaVersion": 1, )", ""), Pointer(""));
  for (const char* v : {"0", "-1", "1.5"})
    expectAt(with(R"("schemaVersion": 1)", std::string(R"("schemaVersion": )") + v),
             Pointer("/schemaVersion"));
}

TEST(Malformed, EnsembleLanes) {
  expectFile("lanes-missing.json", Pointer("/ensemble"), 2, 14);
  expectAt(with(R"("ensemble": {"lanes": {"kick": {"pulse": "1/16"}}}, )", ""), Pointer(""));
  expectAt(with(R"({"lanes": {"kick": {"pulse": "1/16"}}})", "[]"), Pointer("/ensemble"));
  expectAt(with(R"({"kick": {"pulse": "1/16"}})", "[]"), Pointer("/ensemble/lanes"));
}

TEST(Malformed, Names) {
  expectFile("name-with-dot.json", Pointer("/ensemble/lanes/kick.low"), 2, 37);
  expectFile("name-trailing-newline.json", Pointer("/ensemble/lanes/kick\n"), 2, 35);
  for (const char* name : {"1kick", "", "kick low", "kick/a"}) {
    expectAt(with(R"("kick": {"pulse")", std::string("\"") + name + R"(": {"pulse")"),
             Pointer("/ensemble/lanes/" + groovespec::json::pointerToken(name)));
  }
  expectAt(with(R"("statements")", R"("patterns": {"1st": {"euclid": [1, 4]}}, "statements")"),
           Pointer("/patterns/1st"));
}

// Every reserved construct is reported with the names it is under, so 10,000 of
// them under a name of 60,000 characters used to take over a gigabyte.
TEST(Malformed, LongNameIsOneProblem) {
  const std::string name(60000, 'p');
  std::string uses;
  for (int i = 0; i < 10000; ++i) uses += i ? R"(,{"archetype":1})" : R"({"archetype":1})";
  Result r = groovespec::read(R"({"schemaVersion":1,"ensemble":{"lanes":{}},"patterns":{")" + name +
                              R"(":{"union":[)" + uses + R"(]}},"statements":[]})");
  if (const Problem* p = refused(r, "a pattern name of 60,000 characters")) {
    EXPECT_EQ(p->pointer, Pointer("/patterns/" + name));
  }
}

TEST(Malformed, Pulse) {
  expectFile("pulse-zero-denominator.json", Pointer("/ensemble/lanes/kick/pulse"), 2, 43);
  expectFile("pulse-trailing-newline.json", Pointer("/ensemble/lanes/kick/pulse"), 2, 43);
  for (const char* v : {R"("0/16")", R"("1/16 ")", R"("+1/16")", R"("-1/16")", R"("01/16")",
                        R"("1.5/16")", R"("16")", "16", R"("9223372036854775808/1")"})
    expectAt(with(R"("1/16")", v), Pointer("/ensemble/lanes/kick/pulse"));
  expectAt(with(R"({"pulse": "1/16"})", "{}"), Pointer("/ensemble/lanes/kick"));
}

TEST(Malformed, Stratum) {
  expectFile("stratum-unknown.json", Pointer("/ensemble/lanes/kick/stratum"), 2, 62);
  for (const char* v : {R"("LOW")", "1"})
    expectAt(with(R"("pulse": "1/16")", std::string(R"("pulse": "1/16", "stratum": )") + v),
             Pointer("/ensemble/lanes/kick/stratum"));
}

TEST(Malformed, PatternsBlock) {
  expectFile("patterns-not-object.json", Pointer("/patterns"), 3, 14);
  expectAt(with(R"("statements")", R"("patterns": {"x": 5}, "statements")"),
           Pointer("/patterns/x"));
}

TEST(Malformed, ExpressionHasOneOperator) {
  expectFile("two-operators.json", Pointer("/statements/0/play/pattern"), 3, 54);
  expectAt(with(R"({"euclid": [4, 16]})", "{}"), Pointer(kPlay + "/pattern"));
  expectAt(with(R"({"euclid": [4, 16]})", "5"), Pointer(kPlay + "/pattern"));
  expectAt(with(R"({"euclid": [4, 16]})", R"({"spin": 1})"), Pointer(kPlay + "/pattern/spin"));
}

TEST(Malformed, ArgumentShapes) {
  expectFile("argument-shape.json", Pointer("/statements/0/play/pattern/residue/1"), 3, 70);
  expectAt(with(R"({"euclid": [4, 16]})", R"({"rotate": [{"euclid": [1, 4]}, 1.5]})"),
           Pointer(kPlay + "/pattern/rotate/1"));
  expectAt(with(R"({"euclid": [4, 16]})", R"({"ref": "kick.low"})"),
           Pointer(kPlay + "/pattern/ref"));
}

TEST(Malformed, NestingBeyondFourLevels) {
  expectFile("nesting-five.json",
             Pointer("/statements/0/play/pattern/complement/complement/complement/complement"),
             4, 64);
  const std::string leaf = R"({"euclid": [4, 16]})";
  const std::string deep = "/complement/complement/complement/complement";
  expectAt(with(R"("pattern": {"euclid": [4, 16]})",
                R"("pattern": {"euclid": [4, 16]}, "accent": )" + nest(5, leaf)),
           Pointer(kPlay + "/accent" + deep));
  expectAt(with(R"("statements")", R"("patterns": {"x": )" + nest(5, leaf) + R"(}, "statements")"),
           Pointer("/patterns/x" + deep));
  expectReads(with(R"("statements")", R"("patterns": {"x": )" + nest(4, leaf) + R"(}, "statements")"));
}

TEST(Malformed, Statements) {
  expectFile("statement-empty.json", Pointer("/statements/0"), 3, 17);
  expectAt(with(R"(, "statements": [)" + kStatement + "]", ""), Pointer(""));
  expectAt(withStatements("{}"), Pointer("/statements"));
  expectAt(withStatements("[5]"), Pointer("/statements/0"));
  expectAt(withStatements(R"([{"dance": {}}])"), Pointer("/statements/0/dance"));
  expectAt(withStatements(R"([{"play": 5}])"), Pointer(kPlay));
  // Both keys are allowed, and a statement has one.
  expectAt(withStatements(
               R"([{"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}, "role": {}}])"),
           Pointer("/statements/0"));
}

TEST(Malformed, PlayNamesDeclaredLane) {
  expectFile("undeclared-lane.json", Pointer("/statements/0/play/lane"), 3, 35);
  expectAt(withStatements(R"([{"play": {"lane": "kick"}}])"), Pointer(kPlay));
  expectAt(withStatements(R"([{"play": {"pattern": {"euclid": [4, 16]}}}])"), Pointer(kPlay));
  expectAt(withStatements(R"([{"play": {"lane": 5, "pattern": {"euclid": [4, 16]}}}])"),
           Pointer(kPlay + "/lane"));
}

TEST(Malformed, PlayValuesAreReadInOrderWritten) {
  expectAt(withStatements(R"([{"play": {"pattern": {"euclid": [4]}, "lane": "cowbell"}}])"),
           Pointer(kPlay + "/pattern/euclid"));
  expectAt(withStatements(R"([{"play": {"lane": "cowbell", "pattern": {"euclid": [4]}}}])"),
           Pointer(kPlay + "/lane"));
}

TEST(Malformed, TwoPlaysForOneLane) {
  expectFile("two-plays.json", Pointer("/statements/1"), 4, 17);
  expectAt(withStatements("[" + kStatement + ", " + kStatement + "]"), Pointer("/statements/1"));
}

TEST(Malformed, KeyNotAllowed) {
  expectFile("key-not-allowed.json", Pointer("/ensemble/lanes/kick/colour"), 2, 61);
  expectAt(with(R"({"schemaVersion": 1,)", R"({"colour": 1, "schemaVersion": 1,)"),
           Pointer("/colour"));
  expectAt(with(R"({"lanes")", R"({"colour": 1, "lanes")"), Pointer("/ensemble/colour"));
  expectAt(with(R"({"lane": "kick",)", R"({"colour": 1, "lane": "kick",)"),
           Pointer(kPlay + "/colour"));
}

}  // namespace
