// SPDX-License-Identifier: Apache-2.0
#include "expression.h"

#include <gtest/gtest.h>

#include <string>
#include <variant>

namespace {

using groovespec::Pattern;
using groovespec::Problem;
using groovespec::Pulse;
using groovespec::detail::isName;
using groovespec::detail::kOperatorNames;
using groovespec::detail::parsePulse;
using groovespec::detail::Reading;
using groovespec::detail::readExpression;

struct Outcome {
  std::optional<Pattern> pattern;
  std::optional<Problem> problem;
};

Outcome read(const std::string& text) {
  auto parsed = groovespec::json::parse(text);
  auto* value = std::get_if<groovespec::json::Value>(&parsed);
  if (!value) {
    ADD_FAILURE() << "not JSON: " << text;
    return {};
  }
  Reading reading;
  Outcome out;
  out.pattern = readExpression(*value, "/p", 1, reading);
  out.problem = reading.malformed;
  EXPECT_EQ(out.pattern.has_value(), !out.problem.has_value()) << text;
  return out;
}

void expectRead(const std::string& text, const Pattern& expected) {
  auto o = read(text);
  ASSERT_TRUE(o.pattern.has_value()) << text << ": " << (o.problem ? o.problem->reason : "");
  EXPECT_EQ(*o.pattern, expected) << text;
}

void expectRefusedAt(const std::string& text, const std::string& pointer) {
  auto o = read(text);
  ASSERT_TRUE(o.problem.has_value()) << "accepted: " << text;
  EXPECT_EQ(o.problem->kind, Problem::Kind::Malformed) << text;
  ASSERT_TRUE(o.problem->pointer.has_value()) << text;
  EXPECT_EQ(*o.problem->pointer, pointer) << text;
}

TEST(Expression, EachOperator) {
  expectRead(R"({"euclid": [5, 16]})", Pattern::euclid(5, 16));
  expectRead(R"({"residue": [8, [0, 1, 7]]})", Pattern::residue(8, {0, 1, 7}));
  expectRead(R"({"cells": [3, 3, 2]})", Pattern::cells({3, 3, 2}));
  expectRead(R"({"fixed": [4, 12], "steps": 16})", Pattern::fixed({4, 12}, 16));
  expectRead(R"({"steps": 16, "fixed": [4, 12]})", Pattern::fixed({4, 12}, 16));
  expectRead(R"({"union": [{"euclid": [3, 8]}, {"ref": "a"}]})",
             Pattern::unite({Pattern::euclid(3, 8), Pattern::ref("a")}));
  expectRead(R"({"intersect": [{"euclid": [3, 8]}, {"ref": "a"}]})",
             Pattern::intersect({Pattern::euclid(3, 8), Pattern::ref("a")}));
  expectRead(R"({"complement": {"ref": "sieve"}})", Pattern::complement(Pattern::ref("sieve")));
  expectRead(R"({"rotate": [{"cells": [3, 3, 4, 2]}, -1]})",
             Pattern::rotate(Pattern::cells({3, 3, 4, 2}), -1));
  expectRead(R"({"ref": "k-1_b"})", Pattern::ref("k-1_b"));
}

TEST(Expression, ReadingDoesNotEvaluate) {
  expectRead(R"({"euclid": [5, 4]})", Pattern::euclid(5, 4));
  expectRead(R"({"residue": [8, [9]]})", Pattern::residue(8, {9}));
  expectRead(R"({"cells": []})", Pattern::cells({}));
  expectRead(R"({"union": []})", Pattern::unite({}));
  expectRead(R"({"ref": "nowhere"})", Pattern::ref("nowhere"));
}

std::string complements(int n, const std::string& leaf) {
  std::string s;
  for (int i = 0; i < n; ++i) s += R"({"complement": )";
  s += leaf;
  for (int i = 0; i < n; ++i) s += "}";
  return s;
}

TEST(Expression, FourLevelsCountingTheLeaf) {
  auto o = read(complements(3, R"({"euclid": [4, 16]})"));
  EXPECT_TRUE(o.pattern.has_value());
  expectRefusedAt(complements(4, R"({"euclid": [4, 16]})"),
                  "/p/complement/complement/complement/complement");
}

TEST(Expression, LevelIsCheckedBeforeKeysAndShape) {
  const char* fifth = "/p/complement/complement/complement/complement";
  expectRefusedAt(complements(4, R"({"spin":1})"), fifth);
  expectRefusedAt(complements(4, "5"), fifth);
  expectRefusedAt(complements(4, R"({"ref":"x"})"), fifth);
}

TEST(Expression, ArrayLengthBeforeElementsAndCountBeforeSteps) {
  expectRefusedAt(R"({"euclid":[4.0]})", "/p/euclid");
  expectRefusedAt(R"({"euclid":["x",1,2]})", "/p/euclid");
  expectRefusedAt(R"({"steps":4})", "/p/steps");
  expectRefusedAt(R"({"fixed":[0],"steps":4,"euclid":[1,4]})", "/p");
}

TEST(Expression, RefIsALeaf) {
  EXPECT_TRUE(read(complements(3, R"({"ref": "x"})")).pattern.has_value());
}

TEST(Expression, FifthLevelInsideCombinators) {
  expectRefusedAt(
      R"({"union": [{"intersect": [{"complement": {"rotate": [{"euclid": [1, 4]}, 1]}}]}]})",
      "/p/union/0/intersect/0/complement/rotate/0");
}

TEST(Expression, ShapeFaultsPointAtTheValue) {
  struct Case {
    const char* text;
    const char* pointer;
  };
  const Case cases[] = {
      {R"(5)", "/p"},
      {R"({})", "/p"},
      {R"({"euclid": [4, 16], "rotate": 1})", "/p"},
      {R"({"spin": 1})", "/p/spin"},
      {R"({"fixed": [0]})", "/p"},
      {R"({"euclid": [1, 4], "steps": 4})", "/p/steps"},
      {R"({"euclid": [4]})", "/p/euclid"},
      {R"({"euclid": [4, 16, 1]})", "/p/euclid"},
      {R"({"euclid": "4,16"})", "/p/euclid"},
      {R"({"euclid": [4.0, 16]})", "/p/euclid/0"},
      {R"({"residue": [8, 3]})", "/p/residue/1"},
      {R"({"residue": [8]})", "/p/residue"},
      {R"({"cells": 3})", "/p/cells"},
      {R"({"cells": [2, "2"]})", "/p/cells/1"},
      {R"({"fixed": 0, "steps": 4})", "/p/fixed"},
      {R"({"fixed": [0], "steps": "4"})", "/p/steps"},
      {R"({"union": {}})", "/p/union"},
      {R"({"union": [5]})", "/p/union/0"},
      {R"({"complement": []})", "/p/complement"},
      {R"({"rotate": [{"euclid": [1, 4]}]})", "/p/rotate"},
      {R"({"rotate": [1, {"euclid": [1, 4]}]})", "/p/rotate/0"},
      {R"({"rotate": [{"euclid": [1, 4]}, 1.5]})", "/p/rotate/1"},
      {R"({"ref": 5})", "/p/ref"},
      {R"({"ref": "kick.low"})", "/p/ref"},
      {R"({"archetype": "x", "euclid": [1, 4]})", "/p"},
  };
  for (const auto& c : cases) expectRefusedAt(c.text, c.pointer);
}

TEST(Expression, KeysBeforeValues) {
  expectRefusedAt(R"({"euclid": [4.0, 16], "spin": 1})", "/p/spin");
  expectRefusedAt(R"({"euclid": [4.0, 16], "rotate": 1})", "/p");
}

TEST(Expression, SharedSyntax) {
  for (const char* ok : {"kick", "k-1_b", "A"}) EXPECT_TRUE(isName(ok)) << ok;
  for (const char* bad : {"", "1kick", "kick.low", "kick low", "kick/a", "\xC3\xA9"})
    EXPECT_FALSE(isName(bad)) << bad;

  EXPECT_EQ(parsePulse("1/16"), (std::optional<Pulse>{Pulse{1, 16}}));
  EXPECT_EQ(parsePulse("2/32"), (std::optional<Pulse>{Pulse{1, 16}}));
  for (const char* bad : {"1/0", "0/16", "01/16", "+1/16", "1/16 ", "16", "9223372036854775808/1"})
    EXPECT_FALSE(parsePulse(bad).has_value()) << bad;

  const char* expected[] = {"euclid", "residue",   "cells",  "fixed", "union",
                            "intersect", "complement", "rotate", "ref", "moduli"};
  ASSERT_EQ(kOperatorNames.size(), 10u);
  for (std::size_t i = 0; i < 10; ++i) EXPECT_STREQ(kOperatorNames[i], expected[i]);
}

TEST(Expression, ProblemCarriesLineAndColumn) {
  auto o = read("{\"union\": [{\"euclid\": [1, 4]},\n {\"residue\": [8, 3]}]}");
  ASSERT_TRUE(o.problem.has_value());
  EXPECT_EQ(o.problem->kind, Problem::Kind::Malformed);
  EXPECT_EQ(o.problem->pointer, std::optional<std::string>{"/p/union/1/residue/1"});
  EXPECT_EQ(o.problem->line, 2u);
  EXPECT_EQ(o.problem->column, 18u);
}

}  // namespace
