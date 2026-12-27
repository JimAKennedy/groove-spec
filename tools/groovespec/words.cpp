// SPDX-License-Identifier: Apache-2.0
#include "words.h"

#include <cstddef>
#include <cstdint>

namespace groovespec::command {
namespace {

// "1, 2 and 3"
std::string listed(const std::vector<std::string>& items) {
  std::string out;
  for (std::size_t i = 0; i < items.size(); ++i)
    out += (i == 0 ? "" : i + 1 == items.size() ? " and " : ", ") + items[i];
  return out;
}

std::vector<std::string> texts(const std::vector<std::int64_t>& numbers) {
  std::vector<std::string> out;
  for (const std::int64_t n : numbers) out.push_back(std::to_string(n));
  return out;
}

std::string joined(const std::vector<std::string>& items, const std::string& between) {
  std::string out;
  for (const std::string& item : items) out += (out.empty() ? "" : between) + item;
  return out;
}

// Of a pattern inside another.
std::string part(const Pattern& p) {
  if (p.op() == Pattern::Op::Ref) return wordsOf(p);
  return "(" + wordsOf(p) + ")";
}

std::vector<std::string> parts(const std::vector<Pattern>& patterns) {
  std::vector<std::string> out;
  for (const Pattern& p : patterns) out.push_back(part(p));
  return out;
}

}  // namespace

std::string escaped(const std::string& text) {
  std::string out;
  for (const char c : text) {
    const auto byte = static_cast<unsigned char>(c);
    switch (c) {
      case '&': out += "&amp;"; break;
      case '<': out += "&lt;"; break;
      case '>': out += "&gt;"; break;
      case '"': out += "&quot;"; break;
      case '\'': out += "&#39;"; break;
      case '\r': out += "&#13;"; break;
      case '\t':
      case '\n': out += c; break;
      default:
        // HTML has no way to write the other controls. This is the sign for what cannot be shown.
        if (byte < 0x20 || byte == 0x7f) out += "\xEF\xBF\xBD";
        else out += c;
    }
  }
  return out;
}

std::string wordsOf(const Pattern& p) {
  using Op = Pattern::Op;
  const auto number = [&](std::size_t i) { return std::to_string(p.ints().at(i)); };
  switch (p.op()) {
    case Op::Euclid: return number(0) + " in " + number(1) + ", spread evenly";
    case Op::Residue: return (p.list().empty() ? "none" : listed(texts(p.list()))) + " of every " + number(0);
    case Op::Cells: return "cells of " + joined(texts(p.list()), " + ");
    case Op::Fixed: return (p.list().empty() ? "none" : joined(texts(p.list()), ", ")) + " of " + number(0) + (p.ints()[0] == 1 ? " step" : " steps");
    case Op::Union: return joined(parts(p.operands()), " or ");
    case Op::Intersect: return joined(parts(p.operands()), " and ");
    case Op::Complement: return "all but " + part(p.operands()[0]);
    case Op::Rotate: return part(p.operands()[0]) + " turned by " + number(0);
    case Op::Ref: return "<i>" + escaped(p.name()) + "</i>";
    case Op::Moduli: {
      std::vector<std::string> changes;
      for (std::size_t i = 0; i + 1 < p.list().size(); i += 2)
        changes.push_back(std::to_string(p.list()[i]) + " made " + std::to_string(p.list()[i + 1]));
      return part(p.operands()[0]) + " with " + listed(changes) + (p.ints()[0] == 1 ? ", dropping what has no room" : "");
    }
  }
  return "";
}

std::string wordsOf(const Meter& meter) {
  const auto is = [&](Pulse pulse, const std::vector<std::pair<std::string, std::int64_t>>& levels) {
    if (meter.pulse.num != pulse.num || meter.pulse.den != pulse.den || meter.levels.size() != levels.size()) return false;
    for (std::size_t i = 0; i < levels.size(); ++i)
      if (meter.levels[i].name != levels[i].first || meter.levels[i].pattern != Pattern::residue(levels[i].second, {0})) return false;
    return true;
  };
  if (is({1, 4}, {{"bar", 4}, {"half", 2}, {"beat", 1}})) return "4/4";
  if (is({1, 4}, {{"bar", 3}, {"beat", 1}})) return "3/4";
  if (is({1, 8}, {{"bar", 6}, {"beat", 3}})) return "6/8";
  std::vector<std::string> levels;
  for (const MeterLevel& level : meter.levels) levels.push_back(escaped(level.name) + " on " + wordsOf(level.pattern));
  return "counted in " + toString(meter.pulse) + ": " + joined(levels, ", ");
}

}  // namespace groovespec::command
