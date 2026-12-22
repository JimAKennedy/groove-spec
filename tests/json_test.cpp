// SPDX-License-Identifier: Apache-2.0
#include "json.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <variant>

namespace {

using groovespec::json::kMaxDepth;
using groovespec::json::ParseError;
using groovespec::json::Value;

Value parseOk(const std::string& text) {
  auto r = groovespec::json::parse(text);
  if (auto* e = std::get_if<ParseError>(&r)) {
    ADD_FAILURE() << "unexpected refusal: " << e->reason << " at " << e->line << ":" << e->column;
    return Value{};
  }
  return std::get<Value>(r);
}

// Checks pointer, line and column of a refusal; never the reason.
void expectRefused(const std::string& text, const char* pointer, std::size_t line,
                   std::size_t column) {
  auto r = groovespec::json::parse(text);
  auto* e = std::get_if<ParseError>(&r);
  ASSERT_NE(e, nullptr) << "accepted: " << text.substr(0, 40);
  if (pointer == nullptr) {
    EXPECT_FALSE(e->pointer.has_value()) << text.substr(0, 40);
  } else {
    ASSERT_TRUE(e->pointer.has_value()) << text.substr(0, 40);
    EXPECT_EQ(*e->pointer, pointer) << text.substr(0, 40);
  }
  EXPECT_EQ(e->line, line) << text.substr(0, 40);
  EXPECT_EQ(e->column, column) << text.substr(0, 40);
}

std::string repeat(const std::string& s, std::size_t n) {
  std::string out;
  for (std::size_t i = 0; i < n; ++i) out += s;
  return out;
}

}  // namespace

TEST(Json, ParsesEveryType) {
  Value v = parseOk(
      R"({"a": null, "b": true, "c": false, "d": -12, "e": 1.5e3, "f": "x\u00e9\n", "g": [1, {}]})");
  ASSERT_EQ(v.type, Value::Type::Object);
  ASSERT_EQ(v.members.size(), 7u);
  const char* keys[] = {"a", "b", "c", "d", "e", "f", "g"};
  for (std::size_t i = 0; i < 7; ++i) EXPECT_EQ(v.members[i].key, keys[i]);
  EXPECT_EQ(v.members[0].value.type, Value::Type::Null);
  EXPECT_EQ(v.members[1].value.type, Value::Type::Bool);
  EXPECT_TRUE(v.members[1].value.boolean);
  EXPECT_EQ(v.members[2].value.type, Value::Type::Bool);
  EXPECT_FALSE(v.members[2].value.boolean);
  EXPECT_EQ(v.members[3].value.type, Value::Type::Integer);
  EXPECT_EQ(v.members[3].value.integer, -12);
  EXPECT_EQ(v.members[4].value.type, Value::Type::Number);
  EXPECT_EQ(v.members[4].value.text, "1.5e3");
  EXPECT_EQ(v.members[5].value.type, Value::Type::String);
  EXPECT_EQ(v.members[5].value.text, "x\xC3\xA9\n");
  const Value& g = v.members[6].value;
  ASSERT_EQ(g.type, Value::Type::Array);
  ASSERT_EQ(g.items.size(), 2u);
  EXPECT_EQ(g.items[0].type, Value::Type::Integer);
  EXPECT_EQ(g.items[0].integer, 1);
  EXPECT_EQ(g.items[1].type, Value::Type::Object);
  EXPECT_TRUE(g.items[1].members.empty());
}

TEST(Json, IntegersAreExact) {
  Value v = parseOk("4");
  EXPECT_EQ(v.type, Value::Type::Integer);
  EXPECT_EQ(v.integer, 4);
  EXPECT_EQ(parseOk("4.0").type, Value::Type::Number);
  EXPECT_EQ(parseOk("4e0").type, Value::Type::Number);
  v = parseOk("-0");
  EXPECT_EQ(v.type, Value::Type::Integer);
  EXPECT_EQ(v.integer, 0);
  v = parseOk("9223372036854775807");
  EXPECT_EQ(v.type, Value::Type::Integer);
  EXPECT_EQ(v.integer, INT64_MAX);
  v = parseOk("-9223372036854775808");
  EXPECT_EQ(v.type, Value::Type::Integer);
  EXPECT_EQ(v.integer, INT64_MIN);
  expectRefused("9223372036854775808", "", 1, 1);
  expectRefused("[1, 9223372036854775808]", "/1", 1, 5);
  expectRefused("[-9223372036854775809]", "/0", 1, 2);
}

TEST(Json, DuplicateKeysAreRefused) {
  expectRefused(R"({"a": 1, "a": 2})", "/a", 1, 15);
  expectRefused(R"({"a": 1, "\u0061": 2})", "/a", 1, 20);
  expectRefused(R"({"x": {"k": 1, "k": 2}})", "/x/k", 1, 21);
  expectRefused(R"({"a/b": 1, "a/b": 2})", "/a~1b", 1, 19);
  expectRefused(R"({"m~": 1, "m~": 2})", "/m~0", 1, 17);
}

TEST(Json, PositionsCountCodePoints) {
  Value v = parseOk("[\"\xC3\xA9\", 2]");
  ASSERT_EQ(v.items.size(), 2u);
  EXPECT_EQ(v.items[1].line, 1u);
  EXPECT_EQ(v.items[1].column, 7u);
  v = parseOk("{\"a\":\n  [1,\n   true]}");
  const Value& arr = v.members[0].value;
  EXPECT_EQ(arr.line, 2u);
  EXPECT_EQ(arr.column, 3u);
  EXPECT_EQ(arr.items[1].line, 3u);
  EXPECT_EQ(arr.items[1].column, 4u);
}

TEST(Json, SyntaxErrorsHaveNoPointer) {
  expectRefused("", nullptr, 1, 1);
  expectRefused("{", nullptr, 1, 2);
  expectRefused(R"({"a": 1,})", nullptr, 1, 9);
  expectRefused("[1 2]", nullptr, 1, 4);
  expectRefused(R"({"a" 1})", nullptr, 1, 6);
  expectRefused("[01]", nullptr, 1, 3);
  expectRefused("[1.]", nullptr, 1, 4);
  expectRefused("nul", nullptr, 1, 4);
  expectRefused("\"abc", nullptr, 1, 5);
  expectRefused("[1] x", nullptr, 1, 5);
  expectRefused("{\"a\":1}\n\n]", nullptr, 3, 1);
  expectRefused(std::string("\"\x01\"", 3), nullptr, 1, 2);
  expectRefused("\"\xFF\"", nullptr, 1, 2);
  expectRefused(R"("\ud800")", nullptr, 1, 2);
  expectRefused("\xEF\xBB\xBF{}", nullptr, 1, 1);
  expectRefused("[NaN]", nullptr, 1, 2);
}

TEST(Json, DeepNestingIsRefused) {
  ASSERT_EQ(kMaxDepth, 64u);
  Value ok = parseOk(repeat("[", 64) + repeat("]", 64));
  EXPECT_EQ(ok.type, Value::Type::Array);

  // A sixty-fifth level in text that is JSON is refused with its pointer.
  std::string pointer;
  for (std::size_t i = 0; i < 64; ++i) pointer += "/0";
  expectRefused(repeat("[", 65) + repeat("]", 65), pointer.c_str(), 1, 65);
  expectRefused(repeat("[", 100000) + repeat("]", 100000), pointer.c_str(), 1, 65);

  std::string objPointer;
  for (std::size_t i = 0; i < 64; ++i) objPointer += "/a";
  expectRefused(repeat("{\"a\":", 100000) + "1" + repeat("}", 100000), objPointer.c_str(), 1, 321);
}

TEST(Json, UnclosedDeepNestingIsASyntaxFault) {
  // Not JSON, so a syntax fault at one past the end, with no crash.
  expectRefused(repeat("[", 100000), nullptr, 1, 100001);
  expectRefused(repeat("{\"a\":", 100000), nullptr, 1, 500001);
}

TEST(Json, SyntaxIsReportedBeforeValueRules) {
  expectRefused(R"({"a":1,"a":})", nullptr, 1, 12);
  expectRefused(R"({"a":1,"a":2 x)", nullptr, 1, 14);
  expectRefused("99999999999999999999 x", nullptr, 1, 22);
  expectRefused(R"({"a":1,"a":2})", "/a", 1, 12);
  expectRefused(R"([99999999999999999999, 1 x)", nullptr, 1, 26);
}

TEST(Json, BadUtf8IsReportedAtTheFirstByteThatCannotContinue) {
  expectRefused("[\"\xE2\x82x\"]", nullptr, 1, 5);
  expectRefused("[\"\xE2\x82", nullptr, 1, 5);
  expectRefused("[\"\xE0\x80\x80\"]", nullptr, 1, 4);  // overlong
  expectRefused("[\"\xED\xA0\x80\"]", nullptr, 1, 4);  // encoded surrogate
  expectRefused("[\"\xF4\x90\x80\x80\"]", nullptr, 1, 4);  // above U+10FFFF
}

TEST(Json, ASurrogatesPairingIsJudgedOnceTheNextEscapeIsComplete) {
  expectRefused(R"("\ud800\uZZZZ")", nullptr, 1, 10);  // first non-hex digit
  expectRefused(R"("\ud800)", nullptr, 1, 8);           // the text ends too soon
  expectRefused(R"("\ud800\)", nullptr, 1, 9);         // ends inside the next escape
  expectRefused(R"("\ud800\u12)", nullptr, 1, 12);
  expectRefused(R"("\ud800\n")", nullptr, 1, 2);       // complete, not a \u: unpaired
  expectRefused(R"("\ud800\u0041")", nullptr, 1, 2);   // complete, not low: unpaired
  expectRefused(R"("\ud800\x")", nullptr, 1, 9);       // not an escape: fault at the x
  expectRefused(R"("\ud800\ ")", nullptr, 1, 9);
  expectRefused(std::string("\"\\ud800\\\xC3\xA9\"", 11), nullptr, 1, 9);
  expectRefused(R"("\ud800\t")", nullptr, 1, 2);       // a simple escape: unpaired
}

TEST(Json, SurroundingWhitespaceIsAllowed) {
  Value v = parseOk(" \t\r\n{} \n");
  EXPECT_EQ(v.type, Value::Type::Object);
  EXPECT_TRUE(v.members.empty());
  EXPECT_EQ(v.line, 2u);
  EXPECT_EQ(v.column, 1u);
}
