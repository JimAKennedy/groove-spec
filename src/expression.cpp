// SPDX-License-Identifier: Apache-2.0
#include "expression.h"

#include "chance.h"

#include <array>
#include <charconv>
#include <cstdint>
#include <limits>
#include <numeric>
#include <system_error>
#include <utility>

namespace groovespec::detail {

const std::array<const char*, 10> kOperatorNames = {"euclid", "residue",   "cells",
                                                    "fixed",  "union",     "intersect",
                                                    "complement", "rotate", "ref", "moduli"};

bool isName(std::string_view s) {
  constexpr std::size_t kLongestName = 128;  // the language's limit, not an engine's (§4.2)
  if (s.empty() || s.size() > kLongestName) return false;
  auto letter = [](char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); };
  if (!letter(s[0])) return false;
  for (char c : s) {
    if (!letter(c) && !(c >= '0' && c <= '9') && c != '_' && c != '-') return false;
  }
  return true;
}

namespace {

// A run of ASCII digits with no leading zero, within 64 bits.
bool readNumber(std::string_view s, std::int64_t& out) {
  if (s.empty() || (s.size() > 1 && s[0] == '0')) return false;
  std::int64_t v = 0;
  for (char c : s) {
    if (c < '0' || c > '9') return false;
    int d = c - '0';
    if (v > (std::numeric_limits<std::int64_t>::max() - d) / 10) return false;
    v = v * 10 + d;
  }
  out = v;
  return true;
}

}  // namespace

std::optional<Chance> parseChance(std::string_view s) {
  const auto slash = s.find('/');
  if (slash == std::string_view::npos) return std::nullopt;
  std::int64_t num = 0, den = 0;
  if (!readNumber(s.substr(0, slash), num) || !readNumber(s.substr(slash + 1), den))
    return std::nullopt;
  if (den < 1 || den > chance::kGreatest || num > den) return std::nullopt;
  const std::int64_t g = std::gcd(num, den);
  return Chance{num / g, den / g};
}

std::optional<Pulse> parsePulse(std::string_view s) {
  auto slash = s.find('/');
  if (slash == std::string_view::npos) return std::nullopt;
  std::int64_t num = 0, den = 0;
  if (!readNumber(s.substr(0, slash), num) || !readNumber(s.substr(slash + 1), den))
    return std::nullopt;
  if (num == 0 || den == 0) return std::nullopt;
  std::int64_t g = std::gcd(num, den);
  return Pulse{num / g, den / g};
}

namespace {

using json::Value;

constexpr int kMaxLevel = 4;

std::optional<Pattern> fail(Reading& r, const Value& v, const std::string& pointer,
                            std::string reason) {
  Problem p;
  p.kind = Problem::Kind::Malformed;
  p.pointer = pointer;
  p.line = v.line;
  p.column = v.column;
  p.reason = std::move(reason);
  r.malformed = std::move(p);
  return std::nullopt;
}

// A reserved construct at `v`: reported by name, its content not read.
void unsupported(Reading& r, const Value& v, const std::string& pointer, std::string construct) {
  Problem p;
  p.kind = Problem::Kind::Unsupported;
  p.pointer = pointer;
  p.line = v.line;
  p.column = v.column;
  p.reason = "reserved for a later version: " + construct;
  p.construct = std::move(construct);
  r.unsupported.push_back(std::move(p));
}

std::string child(const std::string& pointer, std::string_view key) {
  return pointer + "/" + json::pointerToken(key);
}

std::string child(const std::string& pointer, std::size_t index) {
  return pointer + "/" + std::to_string(index);
}

bool readInt(const Value& v, const std::string& pointer, Reading& r, std::int64_t& out) {
  if (v.type != Value::Type::Integer) {
    fail(r, v, pointer, "an integer is expected");
    return false;
  }
  out = v.integer;
  return true;
}

// An array of integers at `pointer`.
bool readInts(const Value& v, const std::string& pointer, Reading& r,
              std::vector<std::int64_t>& out) {
  if (v.type != Value::Type::Array) {
    fail(r, v, pointer, "an array of integers is expected");
    return false;
  }
  for (std::size_t i = 0; i < v.items.size(); ++i) {
    std::int64_t n = 0;
    if (!readInt(v.items[i], child(pointer, i), r, n)) return false;
    out.push_back(n);
  }
  return true;
}

// An object at `pointer` whose keys are integers, each written in the one shortest way, and whose
// values are integers.
bool readModuli(const Value& v, const std::string& pointer, Reading& r,
                std::vector<std::pair<std::int64_t, std::int64_t>>& out) {
  if (v.type != Value::Type::Object) {
    fail(r, v, pointer, "the moduli to change are an object, such as {\"8\": 7}");
    return false;
  }
  for (const auto& m : v.members) {
    const std::string at = child(pointer, m.key);
    std::int64_t from = 0, to = 0;
    const char* const end = m.key.data() + m.key.size();
    const auto read = std::from_chars(m.key.data(), end, from);
    if (read.ec != std::errc() || std::to_string(from) != m.key) {
      fail(r, m.value, at, "a modulus to change is an integer, written without + or leading zeros");
      return false;
    }
    if (!readInt(m.value, at, r, to)) return false;
    out.emplace_back(from, to);
  }
  return true;
}

bool isOperator(const std::string& key) {
  for (const char* name : kOperatorNames)
    if (key == name) return true;
  return false;
}

}  // namespace

std::optional<Pattern> readExpression(const Value& value, const std::string& pointer, int level,
                                      Reading& reading) {
  if (level > kMaxLevel)
    return fail(reading, value, pointer, "an expression nests at most four levels");
  if (value.type != Value::Type::Object)
    return fail(reading, value, pointer, "a pattern is an object, such as {\"euclid\": [3, 8]}, or {\"ref\": \"a name\"} for a named one");

  // Keys first, in the order written.
  bool hasFixed = false;
  for (const auto& m : value.members)
    if (m.key == "fixed") hasFixed = true;
  const json::Member* op = nullptr;
  const json::Member* steps = nullptr;
  std::size_t operators = 0;
  for (const auto& m : value.members) {
    if (m.key == "steps" && hasFixed) {
      steps = &m;
    } else if (m.key == "archetype") {
      // Reserved (§3.1); it counts as the expression's operator, so it stands alone.
      unsupported(reading, m.value, child(pointer, m.key), "archetype");
      if (!op) op = &m;
      ++operators;
    } else if (m.key == "moduli" && reading.version < 7) {
      return fail(reading, m.value, child(pointer, m.key), "moduli needs schemaVersion 7");
    } else if (isOperator(m.key)) {
      if (!op) op = &m;
      ++operators;
    } else {
      return fail(reading, m.value, child(pointer, m.key), "not an operator: " + m.key);
    }
  }
  if (operators != 1)
    return fail(reading, value, pointer, "an expression has exactly one operator");
  if (op->key == "archetype") return std::nullopt;  // reported; its content is not read
  if (op->key == "fixed" && !steps)
    return fail(reading, value, pointer, "fixed needs steps");

  // Then the arguments, in the order written.
  std::optional<Pattern> result;
  std::vector<std::int64_t> fixedPulses;
  std::int64_t period = 0;
  bool dropped = false;  // a nested expression was reserved: keep reading, yield nothing
  for (const auto& m : value.members) {
    const std::string at = child(pointer, m.key);
    const Value& a = m.value;
    if (m.key == "steps") {
      if (!readInt(a, at, reading, period)) return std::nullopt;
      continue;
    }
    const std::string& k = m.key;
    if (k == "euclid") {
      if (a.type != Value::Type::Array || a.items.size() != 2)
        return fail(reading, a, at, "euclid takes two integers");
      std::int64_t x = 0, y = 0;
      if (!readInt(a.items[0], child(at, std::size_t{0}), reading, x)) return std::nullopt;
      if (!readInt(a.items[1], child(at, std::size_t{1}), reading, y)) return std::nullopt;
      result = Pattern::euclid(x, y);
    } else if (k == "residue") {
      if (a.type != Value::Type::Array || a.items.size() != 2)
        return fail(reading, a, at, "residue takes an integer and an array of integers");
      std::int64_t modulus = 0;
      if (!readInt(a.items[0], child(at, std::size_t{0}), reading, modulus)) return std::nullopt;
      std::vector<std::int64_t> residues;
      if (!readInts(a.items[1], child(at, std::size_t{1}), reading, residues)) return std::nullopt;
      result = Pattern::residue(modulus, std::move(residues));
    } else if (k == "cells") {
      std::vector<std::int64_t> lengths;
      if (!readInts(a, at, reading, lengths)) return std::nullopt;
      result = Pattern::cells(std::move(lengths));
    } else if (k == "fixed") {
      if (!readInts(a, at, reading, fixedPulses)) return std::nullopt;
    } else if (k == "union" || k == "intersect") {
      if (a.type != Value::Type::Array)
        return fail(reading, a, at, k + " takes an array of expressions");
      std::vector<Pattern> operands;
      for (std::size_t i = 0; i < a.items.size(); ++i) {
        auto p = readExpression(a.items[i], child(at, i), level + 1, reading);
        if (!p) {
          if (reading.malformed) return std::nullopt;
          dropped = true;
          continue;
        }
        operands.push_back(std::move(*p));
      }
      result = k == "union" ? Pattern::unite(std::move(operands))
                            : Pattern::intersect(std::move(operands));
    } else if (k == "complement") {
      auto p = readExpression(a, at, level + 1, reading);
      if (!p) {
        if (reading.malformed) return std::nullopt;
        dropped = true;
      } else {
        result = Pattern::complement(std::move(*p));
      }
    } else if (k == "rotate") {
      if (a.type != Value::Type::Array || a.items.size() != 2)
        return fail(reading, a, at, "rotate takes an expression and an integer");
      auto p = readExpression(a.items[0], child(at, std::size_t{0}), level + 1, reading);
      if (!p && reading.malformed) return std::nullopt;
      std::int64_t by = 0;
      if (!readInt(a.items[1], child(at, std::size_t{1}), reading, by)) return std::nullopt;
      if (!p) dropped = true;
      else result = Pattern::rotate(std::move(*p), by);
    } else if (k == "moduli") {
      if (a.type != Value::Type::Array || a.items.size() < 2 || a.items.size() > 3)
        return fail(reading, a, at, "moduli takes an expression, an object such as {\"8\": 7}, and \"wrap\" or \"drop\" if it is to say");
      auto p = readExpression(a.items[0], child(at, std::size_t{0}), level + 1, reading);
      if (!p && reading.malformed) return std::nullopt;
      std::vector<std::pair<std::int64_t, std::int64_t>> changes;
      if (!readModuli(a.items[1], child(at, std::size_t{1}), reading, changes)) return std::nullopt;
      const bool drop = a.items.size() == 3 && a.items[2].type == Value::Type::String && a.items[2].text == "drop";
      if (a.items.size() == 3 && !drop && (a.items[2].type != Value::Type::String || a.items[2].text != "wrap"))
        return fail(reading, a.items[2], child(at, std::size_t{2}), "a remainder with no room is to \"wrap\" or to \"drop\"");
      if (!p) dropped = true;
      else result = Pattern::moduli(std::move(*p), changes, drop ? Pattern::Room::Drop : Pattern::Room::Wrap);
    } else if (k == "ref") {
      if (a.type != Value::Type::String || !isName(a.text))
        return fail(reading, a, at,
                    "ref takes a name: a letter, then letters, digits, _ and -, at most 128 in all");
      result = Pattern::ref(a.text);
    }
  }
  if (dropped) return std::nullopt;
  if (op->key == "fixed") return Pattern::fixed(std::move(fixedPulses), period);
  return result;
}

}  // namespace groovespec::detail
