// SPDX-License-Identifier: Apache-2.0
//
// The JSON parser behind the document reader. It is internal: no public header
// includes it. It reads strict RFC 8259 text and refuses what the tests in
// tests/json_test.cpp refuse: a byte order mark, a repeated key, a lone
// surrogate escape, malformed UTF-8, raw control bytes in strings, and an
// integer that does not fit in 64 bits. It recurses at most kMaxDepth deep,
// counting arrays and objects with the root as depth 1. It allocates, and it
// must not run on an audio thread.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace groovespec::json {

struct Member;

struct Value {
  enum class Type { Null, Bool, Integer, Number, String, Array, Object };
  Type type = Type::Null;
  bool boolean = false;
  std::int64_t integer = 0;
  std::string text;             // String: decoded UTF-8. Number: as written.
  std::vector<Value> items;     // Array, in order
  std::vector<Member> members;  // Object, in the order written
  std::size_t line = 0, column = 0, offset = 0;  // offset: byte index
};

struct Member {
  std::string key;
  Value value;
};

struct ParseError {
  std::optional<std::string> pointer;  // empty: the text is not JSON
  std::size_t line = 0, column = 0;
  std::string reason;
};

constexpr std::size_t kMaxDepth = 64;

std::variant<Value, ParseError> parse(std::string_view text);

std::string pointerToken(std::string_view key);  // RFC 6901 escaping

}  // namespace groovespec::json
