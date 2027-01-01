// SPDX-License-Identifier: Apache-2.0
//
// Reading a whole document. Reading checks shape only; it never evaluates, so
// an invalid pattern nothing uses still reads. The order of checks is the one
// documented in groovespec/document.h and in the language design §4.2.
#include <algorithm>
#include <array>
#include <charconv>
#include <iterator>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "chance.h"
#include "check.h"
#include "expression.h"
#include "groovespec/document.h"
#include "json.h"

namespace groovespec {
namespace {

using detail::isName;
using json::Member;
using json::Value;

// A key the design reserves (§4), and the name it is reported by.
struct Reserved {
  const char* key;
  const char* construct;
};

constexpr std::int64_t kNewestVersion = 9;
// The greatest integer that every JSON tool holds exactly (§3.10).
constexpr std::int64_t kGreatestSeed = 9007199254740991;

// The types of `process` the design reserves (§3.4).
constexpr const char* kReservedProcesses[] = {"konnakol-transform", "korvai-cadence",
                                              "transition"};

Position position(const Value& v) {
  return Position{v.line, v.column};
}

struct Reader {
  Problem problem;  // the malformed fault, when `failed`
  bool failed = false;
  std::vector<Problem> unsupported;  // collected across the whole document
  std::set<std::string> declared;    // lanes
  // What each lane that lists any has, by what a choice gives and the lane: each as written, reduced, and its place.
  std::map<std::pair<Choice::Of, std::string>, std::map<std::string, std::int64_t>> lists;
  std::map<std::string, Tuning> tunings;  // of each lane that has one
  std::set<std::string> passageNames;  // every one the document declares, wherever it is written
  std::set<std::pair<std::string, Choice::Of>> chosen;  // what a statement or a law gives of each lane, in the statements being read
  std::set<std::string> drawn;       // lanes some `keep` names, in the statements being read
  std::int64_t version = 1;          // the document's
  bool seeded = false;               // whether it has a seed
  std::set<std::string> played;      // lanes some play names, whatever its pattern yields
  // The spans of each lane's shifts, and those of its constructions and reductions: `from`
  // and then `to`.
  std::map<std::pair<std::string, bool>, std::map<std::int64_t, std::int64_t>> spans;

  void unsupport(const Value& at, const std::string& pointer, std::string construct) {
    Problem p;
    p.kind = Problem::Kind::Unsupported;
    p.pointer = pointer;
    p.line = at.line;
    p.column = at.column;
    p.reason = "reserved for a later version: " + construct;
    p.construct = std::move(construct);
    unsupported.push_back(std::move(p));
  }

  bool fail(const Value& at, const std::string& pointer, std::string reason) {
    problem = Problem{};
    problem.kind = Problem::Kind::Malformed;
    problem.pointer = pointer;
    problem.line = at.line;
    problem.column = at.column;
    problem.reason = std::move(reason);
    failed = true;
    return false;
  }

  static std::string child(const std::string& pointer, std::string_view key) {
    return pointer + "/" + json::pointerToken(key);
  }

  // The version that `key` came in, where an object of an earlier one does not have it, else 0.
  static int cameIn(std::string_view object, std::string_view key) {
    struct Came {
      std::string_view object, key;
      int version;
    };
    static constexpr Came kCame[] = {
        {"the document", "meter", 2},   {"the document", "passages", 2}, {"the document", "arrangement", 2},
        {"a statement", "process", 3},  {"the document", "title", 4},    {"the document", "comment", 4},
        {"a passage", "comment", 4},    {"a lane", "comment", 4},        {"a lane", "voices", 4},
        {"a lane", "pitch", 4},         {"a statement", "voice", 4},     {"a statement", "pitch", 4},
        {"the document", "seed", 5},    {"a statement", "law", 5},
        {"a lane's pitch", "origin", 6}, {"a pitch", "from", 6},         {"a law", "from", 6},
        {"a law", "like", 6},           {"a lane", "lengths", 6},        {"a lane", "dynamics", 6},
        {"a statement", "length", 6},   {"a statement", "dynamic", 6},   {"a law", "length", 6},
        {"a law", "dynamic", 6},        {"play", "then", 7},             {"a pitch", "then", 7},
        {"a law", "then", 7},            {"a law", "to", 7},              {"a law", "span", 7},
        {"the document", "grid", 7},     {"an entry", "length", 8},       {"an entry", "times", 8},
        {"a pitch", "origin", 9},        {"a law", "origin", 9},         {"a change of scale", "origin", 9}};
    for (const Came& c : kCame)
      if (c.object == object && c.key == key) return c.version;
    return 0;
  }

  // `v` is an object at `pointer`, whose keys are all among `allowed` or
  // `reserved`. A reserved key is allowed and reported by name at its value;
  // its value is not read. A malformed fault later wins over it.
  bool keys(const Value& v, const std::string& pointer, std::initializer_list<const char*> allowed,
            const char* what, std::initializer_list<Reserved> reserved = {}) {
    if (v.type != Value::Type::Object) return fail(v, pointer, std::string(what) + " is an object");
    for (const Member& m : v.members) {
      bool ok = false;
      for (const char* a : allowed) ok = ok || m.key == a;
      if (ok) continue;
      const int came = version < cameIn(what, m.key) ? cameIn(what, m.key) : 0;
      const std::string later = m.key + " needs schemaVersion " + std::to_string(came);
      bool isReservedKey = false;
      for (const Reserved& r : reserved) {
        if (m.key != r.key) continue;
        isReservedKey = true;
        std::string construct = r.construct;
        // A `process` of type `transition` is reported as `transition` (§4).
        if (m.key == "process" && m.value.type == Value::Type::Object) {
          const Value* type = find(m.value, "type");
          if (type && type->type == Value::Type::String && type->text == "transition")
            construct = "transition";
        }
        unsupport(m.value, child(pointer, m.key), std::move(construct));
        if (came && unsupported.back().construct == m.key) unsupported.back().reason = later;
        break;
      }
      if (!isReservedKey)
        return fail(m.value, child(pointer, m.key), came ? later : "key not allowed: " + m.key);
    }
    return true;
  }

  // An expression returned nothing: a malformed fault stops reading; otherwise
  // it recorded unsupported problems, which are collected. Never silent.
  bool absorb(const detail::Reading& reading, const Value& at, const std::string& pointer) {
    if (reading.malformed) {
      problem = *reading.malformed;
      failed = true;
      return false;
    }
    if (reading.unsupported.empty())
      return fail(at, pointer, "an expression could not be read");
    unsupported.insert(unsupported.end(), reading.unsupported.begin(), reading.unsupported.end());
    return true;
  }

  // The value of `key` in `v`, or null.
  static const Value* find(const Value& v, std::string_view key) {
    for (const Member& m : v.members)
      if (m.key == key) return &m.value;
    return nullptr;
  }

  // An object of names; every name is checked before any value is read.
  bool names(const Value& v, const std::string& pointer, const char* what) {
    if (v.type != Value::Type::Object) return fail(v, pointer, std::string(what) + " is an object");
    for (const Member& m : v.members)
      if (!isName(m.key))
        return fail(m.value, child(pointer, m.key),
                    "a name is a letter, then letters, digits, _ and -, at most 128 in all: " + m.key);
    return true;
  }

  // A title or a comment.
  bool text(const Value& v, const std::string& pointer, std::optional<std::string>& out) {
    if (v.type != Value::Type::String) return fail(v, pointer, "a title or a comment is a string");
    out = v.text;
    return true;
  }

  bool namesOfVoices(const Value& v, const std::string& pointer, Lane& l) {
    if (v.type != Value::Type::Array || v.items.empty())
      return fail(v, pointer, "voices is a list of names, not empty");
    auto& places = lists[{Choice::Of::Voice, l.name}];
    for (std::size_t i = 0; i < v.items.size(); ++i) {
      const Value& item = v.items[i];
      const std::string at = pointer + "/" + std::to_string(i);
      if (item.type != Value::Type::String || !isName(item.text)) return fail(item, at, "a voice is named by a name");
      if (!places.emplace(item.text, static_cast<std::int64_t>(i)).second)
        return fail(item, at, "the lane has this voice already: " + item.text);
      l.voices.push_back(item.text);
    }
    return true;
  }

  bool lengths(const Value& v, const std::string& pointer, Lane& l) {
    if (v.type != Value::Type::Array || v.items.empty())
      return fail(v, pointer, "lengths is a list of fractions of a whole note, not empty");
    auto& places = lists[{Choice::Of::Length, l.name}];
    for (std::size_t i = 0; i < v.items.size(); ++i) {
      const Value& item = v.items[i];
      const std::string at = pointer + "/" + std::to_string(i);
      const auto length = item.type == Value::Type::String ? detail::parsePulse(item.text) : std::nullopt;
      if (!length) return fail(item, at, "a length is a string \"p/q\" of positive integers, a fraction of a whole note");
      if (!places.emplace(toString(*length), static_cast<std::int64_t>(i)).second)
        return fail(item, at, "the lane has this length already: " + toString(*length));
      l.lengths.push_back(*length);
    }
    return true;
  }

  bool dynamics(const Value& v, const std::string& pointer, Lane& l) {
    if (v.type != Value::Type::Array || v.items.empty())
      return fail(v, pointer, "dynamics is a list of marks, not empty");
    auto& places = lists[{Choice::Of::Dynamic, l.name}];
    for (std::size_t i = 0; i < v.items.size(); ++i) {
      const Value& item = v.items[i];
      const std::string at = pointer + "/" + std::to_string(i);
      const auto mark = std::find(detail::kDynamicNames.begin(), detail::kDynamicNames.end(),
                                  item.type == Value::Type::String ? item.text : "");
      if (mark == detail::kDynamicNames.end()) return fail(item, at, "a mark is one of ppp, pp, p, mp, mf, f, ff and fff");
      if (!places.emplace(item.text, static_cast<std::int64_t>(i)).second)
        return fail(item, at, "the lane has this mark already: " + item.text);
      l.dynamics.push_back(static_cast<Dynamic>(mark - detail::kDynamicNames.begin()));
    }
    return true;
  }

  // Whether lane `name` has what a choice of `of` gives, and if not, the fault at `lane`.
  bool has(Choice::Of of, const Value& lane, const std::string& pointer) {
    if (of == Choice::Of::Step ? tunings.count(lane.text) != 0 : lists.count({of, lane.text}) != 0) return true;
    static constexpr std::array<const char*, 4> kLacks = {"names no voices: give it some", "has no pitch: give it one", "has no lengths: give it some", "has no dynamics: give it some"};
    return fail(lane, pointer, "lane '" + lane.text + "' " + kLacks[static_cast<std::size_t>(of)] + " in the ensemble");
  }

  bool tuning(const Value& v, const std::string& pointer, Lane& l) {
    if (!(version >= 6 ? keys(v, pointer, {"unit", "origin", "range"}, "a lane's pitch")
                       : keys(v, pointer, {"unit", "range"}, "a lane's pitch")))
      return false;
    if (!find(v, "unit") || !find(v, "range")) return fail(v, pointer, "a lane's pitch needs a unit and a range");
    Tuning t;
    for (const Member& m : v.members) {
      const std::string at = child(pointer, m.key);
      if (m.key == "unit") {
        const auto unit = m.value.type == Value::Type::String ? detail::parseUnit(m.value.text) : std::nullopt;
        if (!unit) return fail(m.value, at, "a unit is a string \"p/q octave\", with p and q positive integers");
        t.unit = *unit;
        continue;
      }
      if (m.key == "origin") {
        if (!note(m.value, at, t.origin)) return false;
        continue;
      }
      if (m.value.type != Value::Type::Array || m.value.items.size() != 2)
        return fail(m.value, at, "a range is a list of its lowest step and its highest");
      for (std::size_t i = 0; i < 2; ++i) {
        const Value& end = m.value.items[i];
        if (end.type != Value::Type::Integer)
          return fail(end, at + "/" + std::to_string(i), "a range is two steps, which are integers");
        (i == 0 ? t.low : t.high) = end.integer;
      }
      if (t.low > 0 || t.high < 0) return fail(m.value, at, "a range goes from 0 or below to 0 or above");
    }
    l.tuning = t;
    tunings.emplace(l.name, t);
    return true;
  }

  bool lane(const Member& m, const std::string& pointer, Document& doc) {
    const Value& v = m.value;
    const std::initializer_list<Reserved> reserved = {{"articulation", "lanes.*.articulation"}};
    if (!(doc.version >= 6   ? keys(v, pointer, {"pulse", "stratum", "comment", "voices", "pitch", "lengths", "dynamics"}, "a lane", reserved)
          : doc.version >= 4 ? keys(v, pointer, {"pulse", "stratum", "comment", "voices", "pitch"}, "a lane", reserved)
                           : keys(v, pointer, {"pulse", "stratum"}, "a lane", reserved)))
      return false;
    if (!find(v, "pulse")) return fail(v, pointer, "a lane needs a pulse");
    Lane l;
    l.name = m.key;
    for (const Member& f : v.members) {
      const std::string at = child(pointer, f.key);
      if (f.key == "articulation") {
        continue;  // reserved: reported by keys(), not read
      } else if (f.key == "pulse") {
        if (!pulse(f.value, at, l.pulse)) return false;
      } else if (f.key == "comment") {
        if (!text(f.value, at, l.comment)) return false;
      } else if (f.key == "voices") {
        if (!namesOfVoices(f.value, at, l)) return false;
      } else if (f.key == "pitch") {
        if (!tuning(f.value, at, l)) return false;
      } else if (f.key == "lengths") {
        if (!lengths(f.value, at, l)) return false;
      } else if (f.key == "dynamics") {
        if (!dynamics(f.value, at, l)) return false;
      } else {
        const std::string* s = f.value.type == Value::Type::String ? &f.value.text : nullptr;
        if (!s || (*s != "low" && *s != "mid" && *s != "high"))
          return fail(f.value, at, "stratum is low, mid or high");
        l.stratum = *s;
      }
    }
    declared.insert(l.name);
    doc.lanes.push_back(std::move(l));
    return true;
  }

  bool ensemble(const Value& v, Document& doc) {
    if (!keys(v, "/ensemble", {"lanes"}, "ensemble", {{"template", "ensemble.template"}}))
      return false;
    const Value* lanes = find(v, "lanes");
    if (!lanes) return fail(v, "/ensemble", "ensemble needs lanes");
    const std::string at = "/ensemble/lanes";
    if (!names(*lanes, at, "lanes")) return false;
    for (const Member& m : lanes->members)
      if (!lane(m, child(at, m.key), doc)) return false;
    return true;
  }

  bool patterns(const Value& v, Document& doc) {
    if (!names(v, "/patterns", "patterns")) return false;
    for (const Member& m : v.members) {
      detail::Reading reading;
      reading.version = version;
      auto p = detail::readExpression(m.value, child("/patterns", m.key), 1, reading);
      if (!p) {
        if (!absorb(reading, m.value, child("/patterns", m.key))) return false;
        continue;  // reported as unsupported: the document will be refused
      }
      doc.patterns.emplace(m.key, std::move(*p));
      doc.patternOrder.push_back(m.key);
      doc.patternsAt.push_back(position(m.value));
    }
    return true;
  }

  bool expression(const Value& v, const std::string& pointer, std::optional<Pattern>& out) {
    detail::Reading reading;
    reading.version = version;
    out = detail::readExpression(v, pointer, 1, reading);
    if (!out) return absorb(reading, v, pointer);
    return true;
  }

  bool pulse(const Value& v, const std::string& pointer, Pulse& out) {
    std::optional<Pulse> p;
    if (v.type == Value::Type::String) p = detail::parsePulse(v.text);
    if (!p) return fail(v, pointer, "a pulse is a string \"p/q\" of positive integers");
    out = *p;
    return true;
  }

  static MeterLevel every(const char* name, std::int64_t pulses) {
    return MeterLevel{name, Pattern::residue(pulses, {0})};
  }

  bool groups(const Value& v, const std::string& pointer, Meter& meter) {
    if (v.type != Value::Type::Array || v.items.empty())
      return fail(v, pointer, "groups is an array of at least one integer");
    std::vector<std::int64_t> groups;
    std::int64_t bar = 0;
    bool fits = true;
    for (std::size_t i = 0; i < v.items.size(); ++i) {
      const Value& item = v.items[i];
      if (item.type != Value::Type::Integer || item.integer < 1)
        return fail(item, pointer + "/" + std::to_string(i), "a group is an integer of at least 1");
      groups.push_back(item.integer);
      fits = fits && item.integer <= std::numeric_limits<std::int64_t>::max() - bar;
      if (fits) bar += item.integer;
    }
    const Pattern beat = Pattern::cells(std::move(groups));
    // Evaluating the cells refuses a bar that 64 bits do not hold.
    meter.levels.push_back(fits ? every("bar", bar) : MeterLevel{"bar", beat});
    meter.levels.push_back(MeterLevel{"beat", beat});
    return true;
  }

  bool levels(const Value& v, const std::string& pointer, Meter& meter) {
    if (v.type != Value::Type::Array) return fail(v, pointer, "levels is an array");
    std::set<std::string> named;
    for (std::size_t i = 0; i < v.items.size(); ++i) {
      const Value& item = v.items[i];
      const std::string at = pointer + "/" + std::to_string(i);
      if (!keys(item, at, {"name", "pattern"}, "a level")) return false;
      if (!find(item, "name") || !find(item, "pattern"))
        return fail(item, at, "a level needs a name and a pattern");
      MeterLevel level{"", Pattern::ref("x")};
      std::optional<Pattern> pattern;
      for (const Member& m : item.members) {
        const std::string where = child(at, m.key);
        if (m.key == "pattern") {
          level.at = position(m.value);
          if (!expression(m.value, where, pattern)) return false;
          continue;
        }
        if (m.value.type != Value::Type::String || !isName(m.value.text))
          return fail(m.value, where, "a level's name is a name");
        if (!named.insert(m.value.text).second)
          return fail(item, at, "a meter has one level named " + m.value.text);
        level.name = m.value.text;
      }
      if (!pattern) continue;  // reported as unsupported: the document will be refused
      level.pattern = std::move(*pattern);
      meter.levels.push_back(std::move(level));
    }
    if (!named.count("bar")) return fail(v, pointer, "one of a meter's levels is named bar");
    return true;
  }

  bool meter(const Value& v, const std::string& pointer, std::optional<Meter>& out) {
    Meter meter{Pulse{1, 4}, {}};
    meter.at = position(v);
    if (v.type == Value::Type::String) {
      meter.shortForm = true;
      if (v.text == "4/4") {
        meter.levels = {every("bar", 4), every("half", 2), every("beat", 1)};
      } else if (v.text == "3/4") {
        meter.levels = {every("bar", 3), every("beat", 1)};
      } else if (v.text == "6/8") {
        meter.pulse = Pulse{1, 8};
        meter.levels = {every("bar", 6), every("beat", 3)};
      } else {
        return fail(v, pointer, "a meter written as a string is 4/4, 3/4 or 6/8");
      }
    } else {
      if (!keys(v, pointer, {"pulse", "levels", "groups"}, "a meter")) return false;
      meter.shortForm = find(v, "groups") != nullptr;
      if (!find(v, "pulse")) return fail(v, pointer, "a meter needs a pulse");
      if (meter.shortForm == (find(v, "levels") != nullptr))
        return fail(v, pointer, "a meter has either groups or levels");
      for (const Member& m : v.members) {
        const std::string at = child(pointer, m.key);
        if (!(m.key == "pulse"    ? pulse(m.value, at, meter.pulse)
              : m.key == "groups" ? groups(m.value, at, meter)
                                  : levels(m.value, at, meter)))
          return false;
      }
    }
    for (MeterLevel& level : meter.levels)
      if (meter.shortForm) level.at = meter.at;
    out = std::move(meter);
    return true;
  }

  // One pattern or, from version 2, a list of them that is not empty.
  bool accent(const Value& v, const std::string& pointer, Play& p) {
    p.accentIsList = version >= 2 && v.type == Value::Type::Array;
    if (version < 2 && v.type == Value::Type::Array)
      return fail(v, pointer, "a list of accents needs schemaVersion 2");
    if (p.accentIsList && v.items.empty())
      return fail(v, pointer, "an accent list is not empty");
    const std::size_t count = p.accentIsList ? v.items.size() : 1;
    for (std::size_t i = 0; i < count; ++i) {
      const Value& item = p.accentIsList ? v.items[i] : v;
      const std::string at = p.accentIsList ? pointer + "/" + std::to_string(i) : pointer;
      Accent read;
      if (!accentItem(item, at, read)) return false;
      if (read.pattern || !read.level.empty()) p.accents.push_back(std::move(read));
    }
    return true;
  }

  // One item of an accent, or a place. It is left empty for a reserved construct.
  bool accentItem(const Value& item, const std::string& at, Accent& out) {
    out.at = position(item);
    const Value* level = version >= 2 && item.type == Value::Type::Object ? find(item, "meter") : nullptr;
    if (!level) return expression(item, at, out.pattern);
    if (!keys(item, at, {"meter"}, "a level of the meter")) return false;
    if (level->type != Value::Type::String || !isName(level->text))
      return fail(*level, child(at, "meter"), "a level of the meter is named by a name");
    out.level = level->text;
    return true;
  }

  // A `voice`, `pitch`, `length` or `dynamic` statement, which differ only in what they give.
  bool choice(const Value& statement, std::size_t index, const std::string& at, bool metered,
              std::vector<Choice>& choices) {
    const std::string kind = statement.members[0].key, pointer = at + "/" + kind;
    const auto of = static_cast<Choice::Of>(std::find(detail::kChoiceNames.begin(), detail::kChoiceNames.end(), kind) - detail::kChoiceNames.begin());
    const bool steps = of == Choice::Of::Step;
    const std::string what = "a " + kind;
    const Value& v = statement.members[0].value;
    if (!(steps && version >= 9 ? keys(v, pointer, {"lane", "cycle", "where", "else", "from", "then", "origin"}, "a pitch")
          : steps && version >= 7 ? keys(v, pointer, {"lane", "cycle", "where", "else", "from", "then"}, "a pitch")
          : steps && version >= 6 ? keys(v, pointer, {"lane", "cycle", "where", "else", "from"}, "a pitch")
                                : keys(v, pointer, {"lane", "cycle", "where", "else"}, what.c_str())))
      return false;
    const bool scaled = find(v, "from") != nullptr;
    const Value* lane = find(v, "lane");
    const bool inTurn = find(v, "cycle") && !find(v, "where") && !find(v, "else");
    const bool byPlace = !find(v, "cycle") && find(v, "where") && find(v, "else");
    if (!lane || (!inTurn && !byPlace))
      return fail(v, pointer, what + " needs a lane, and either a cycle or both where and else");
    if (!declaredLane(*lane, child(pointer, "lane"))) return false;
    if (!has(of, *lane, child(pointer, "lane"))) return false;
    const auto known = lists.find({of, lane->text});
    const auto tuned = tunings.find(lane->text);
    const auto one = [&](const Value& given, const std::string& where, std::int64_t& out) {
      if (steps && scaled) {
        if (given.type != Value::Type::Integer) return fail(given, where, "a member of a scale is counted by an integer, 0 the lowest at step 0 or above");
        out = given.integer;
        return true;
      }
      if (steps) {
        const Tuning& range = tuned->second;
        if (given.type != Value::Type::Integer || given.integer < range.low || given.integer > range.high)
          return fail(given, where, "a step of lane '" + lane->text + "' is an integer from " +
                                        std::to_string(range.low) + " to " + std::to_string(range.high));
        out = given.integer;
        return true;
      }
      std::string text = given.type == Value::Type::String ? given.text : "";
      if (of == Choice::Of::Length) {
        const auto length = detail::parsePulse(text);
        text = length ? toString(*length) : "";
      }
      const auto found = known->second.find(text);
      if (found == known->second.end()) return fail(given, where, "not a " + kind + " of lane '" + lane->text + "': take one that its " + kind + "s list, or add this to them");
      out = found->second;
      return true;
    };
    Choice c;
    c.of = of;
    c.statement = index;
    c.lane = lane->text;
    c.at = position(v);
    for (const Member& m : v.members) {
      const std::string where = child(pointer, m.key);
      if (m.key == "lane") continue;
      if (m.key == "from") {
        if (!scale(m.value, where, c.from, c.fromAt)) return false;
        continue;
      }
      if (m.key == "then") {
        if (!then(m.value, where, "from", metered, c.lane, c.then)) return false;
        continue;
      }
      if (m.key == "origin") {
        if (!countedFrom(m.value, where, c.lane, scaled || find(v, "then"), c.origin)) return false;
        continue;
      }
      if (m.key == "else") {
        if (!one(m.value, where, c.otherwise)) return false;
        continue;
      }
      if (m.value.type != Value::Type::Array || m.value.items.empty())
        return fail(m.value, where, m.key + " is a list, not empty");
      for (std::size_t i = 0; i < m.value.items.size(); ++i) {
        const Value& item = m.value.items[i];
        const std::string here = where + "/" + std::to_string(i);
        if (m.key == "cycle") {
          if (!one(item, here, c.cycle.emplace_back())) return false;
          continue;
        }
        if (!keys(item, here, {"use", "in"}, "a place")) return false;
        if (!find(item, "use") || !find(item, "in")) return fail(item, here, "a place needs use and in");
        Choice::Place& place = c.where.emplace_back();
        for (const Member& part : item.members)
          if (!(part.key == "use" ? one(part.value, child(here, "use"), place.use)
                                  : accentItem(part.value, child(here, "in"), place.in)))
            return false;
      }
    }
    if (!chosen.emplace(c.lane, of).second)
      return fail(statement, at, "a lane has at most one " + kind + " statement, or a law in its place: " + c.lane);
    choices.push_back(std::move(c));
    return true;
  }

  // A `from`. Where it holds a reserved construct it is left out, and the document is refused.
  bool scale(const Value& v, const std::string& pointer, std::optional<Pattern>& out, Position& at) {
    at = position(v);
    return expression(v, pointer, out);
  }

  // A note, of a lane or of a sieve.
  bool note(const Value& v, const std::string& pointer, std::optional<std::int32_t>& out) {
    out = v.type == Value::Type::String ? detail::parseNote(v.text) : std::nullopt;
    return out || fail(v, pointer, "an origin is a note's name such as \"C3\", \"F#2\" or \"Bb4\", from \"C0\" to \"B9\"; \"C4\" is middle C");
  }

  // The `origin` of a sieve of `lane`, whose tuning is known. `counts`: whether there is a sieve to count from it.
  bool countedFrom(const Value& v, const std::string& pointer, const std::string& lane, bool counts, std::optional<std::int32_t>& out) {
    if (!note(v, pointer, out)) return false;
    const Tuning& tuning = tunings.at(lane);
    if (!tuning.origin) return fail(v, pointer, "lane '" + lane + "' has no origin to count from: give its pitch one, such as \"C3\", if it plays notes");
    if (!counts) return fail(v, pointer, "an origin says from which note a sieve is counted, and there is none here: steps are counted from the lane's own origin");
    if (!detail::unitsAbove(tuning, *out))
      return fail(v, pointer, "lane '" + lane + "' has no step on " + v.text + ": from its origin, " + noteName(*tuning.origin) + ", that is no whole number of its units that 64 bits hold");
    return true;
  }

  // A `then`: what a statement for `lane` changes to, each a `key` from the start of a bar on. One that holds a
  // reserved construct is left out, and the document is refused.
  bool then(const Value& v, const std::string& pointer, const char* key, bool metered, const std::string& lane, std::vector<Then>& out) {
    const bool scales = std::string_view(key) == "from";
    if (v.type != Value::Type::Array || v.items.empty())
      return fail(v, pointer, std::string("then is a list, not empty, of objects such as {\"at\": 4, \"") + key + "\": {\"euclid\": [3, 8]}}");
    std::int64_t before = 0;
    for (std::size_t i = 0; i < v.items.size(); ++i) {
      const Value& item = v.items[i];
      const std::string at = pointer + "/" + std::to_string(i);
      if (!(scales && version >= 9 ? keys(item, at, {"at", key, "origin"}, "a change of scale") : keys(item, at, {"at", key}, scales ? "a change of scale" : "a change"))) return false;
      if (!find(item, "at") || !find(item, key)) return fail(item, at, std::string("a change needs at, a number of bars, and ") + key);
      std::int64_t bar = 0;
      std::optional<Pattern> pattern;
      Position patternAt;
      std::optional<std::int32_t> origin;
      for (const Member& m : item.members) {
        const std::string where = child(at, m.key);
        if (m.key == "origin") {
          if (!countedFrom(m.value, where, lane, true, origin)) return false;
          continue;
        }
        if (m.key != "at") {
          if (!scale(m.value, where, pattern, patternAt)) return false;
          continue;
        }
        if (m.value.type != Value::Type::Integer || m.value.integer <= before)
          return fail(m.value, where, "a change comes at the start of a bar, an integer above " + std::to_string(before) +
                                          (before == 0 ? "" : ", where the one before it comes"));
        if (!metered) return fail(m.value, where, "there is no meter to say how long a bar is");
        bar = before = m.value.integer;
      }
      if (pattern) out.push_back(Then{bar, *std::move(pattern), patternAt, origin});
    }
    return true;
  }

  bool weightOf(const Value& v, const std::string& pointer, std::int64_t& out) {
    if (v.type != Value::Type::Integer || v.integer < 0 || v.integer > chance::kGreatest)
      return fail(v, pointer, "a weight is an integer from 0 to " + std::to_string(chance::kGreatest));
    out = v.integer;
    return true;
  }

  // The weights of a law for steps, given by patterns. What they add up to is known when those are evaluated.
  bool weightsByPattern(const Value& v, const std::string& pointer, Law& law) {
    if (!keys(v, pointer, {"where", "else"}, "a law's weights by pattern")) {
      problem.reason = "weights are given either by pattern, with where and else, or step by step";
      return false;
    }
    if (!find(v, "where") || !find(v, "else")) return fail(v, pointer, "weights by pattern need where, a list, and else, the weight of every other step");
    for (const Member& m : v.members) {
      const std::string at = child(pointer, m.key);
      if (m.key == "else") {
        if (!weightOf(m.value, at, law.otherwise)) return false;
        continue;
      }
      if (m.value.type != Value::Type::Array || m.value.items.empty())
        return fail(m.value, at, "where is a list, not empty, of objects such as {\"weight\": 2, \"in\": {\"residue\": [12, [0, 4, 7]]}}");
      for (std::size_t i = 0; i < m.value.items.size(); ++i) {
        const Value& item = m.value.items[i];
        const std::string here = at + "/" + std::to_string(i);
        if (!keys(item, here, {"weight", "in", "origin"}, "an item of where")) return false;
        if (!find(item, "weight") || !find(item, "in")) return fail(item, here, "an item of where needs weight, and in, a pattern of steps");
        std::int64_t weight = 0;
        std::optional<Pattern> in;
        Position inAt;
        std::optional<std::int32_t> origin;
        for (const Member& part : item.members)
          if (!(part.key == "weight" ? weightOf(part.value, child(here, "weight"), weight) : part.key == "origin" ? countedFrom(part.value, child(here, "origin"), law.lane, true, origin)
                                         : scale(part.value, child(here, "in"), in, inAt))) return false;
        if (in) law.where.push_back(WeightPlace{weight, *std::move(in), inAt, origin});
      }
    }
    return true;
  }

  // The weights of a law that draws one of several. `scaled`: whether the law has a `from`, whose members
  // its keys then count.
  bool weights(const Value& v, const std::string& pointer, bool scaled, Law& law) {
    const bool steps = law.kind == Law::Kind::Pitch;
    if (steps && version >= 6 && v.type == Value::Type::String && v.text == "any") {
      law.any = true;
      return true;
    }
    if (v.type != Value::Type::Object)
      return fail(v, pointer, std::string("the weights of a law are an object, such as ") + (steps ? "{\"0\": 3, \"2\": 1}" :
                              law.kind == Law::Kind::Length ? "{\"1/8\": 3, \"1/4\": 1}" : law.kind == Law::Kind::Dynamic ? "{\"mf\": 3, \"pp\": 1}" : "{\"open\": 1}"));
    const bool byPattern = steps && (find(v, "where") || find(v, "else"));
    if (byPattern && version >= 9) return weightsByPattern(v, pointer, law);
    std::int64_t sum = 0;
    for (const Member& m : v.members) {
      const std::string where = child(pointer, m.key);
      if (byPattern && (m.key == "where" || m.key == "else")) return fail(m.value, where, m.key + " in the weights of a law needs schemaVersion 9");
      Weight weight;
      if (steps) {
        const Tuning& range = tunings.at(law.lane);
        const char* const end = m.key.data() + m.key.size();
        const auto read = std::from_chars(m.key.data(), end, weight.of);
        const bool written = read.ec == std::errc() && std::to_string(weight.of) == m.key;
        if (scaled && !written)
          return fail(m.value, where, "a member of a scale is counted by an integer, written without + or leading zeros");
        // Written back, it must be the same: one step has one key.
        if (!scaled && (!written || weight.of < range.low || weight.of > range.high))
          return fail(m.value, where, "a step of lane '" + law.lane + "' is an integer from " + std::to_string(range.low) + " to " +
                                          std::to_string(range.high) + ", written without + or leading zeros");
      } else {
        const auto& known = lists.at({detail::drawnBy(law.kind), law.lane});
        const auto found = known.find(m.key);
        if (found == known.end())
          return fail(m.value, where, "lane '" + law.lane + "' has no " + detail::kLawNames[static_cast<std::size_t>(law.kind)] + " '" + m.key + "'" +
                                          (law.kind == Law::Kind::Length ? "; a length is written reduced here" : ""));
        weight.of = found->second;
      }
      if (!weightOf(m.value, where, weight.weight)) return false;
      sum = std::min(sum + weight.weight, chance::kGreatest + 1);
      law.weights.push_back(weight);
    }
    if (sum == 0) return fail(v, pointer, "a law needs a weight above 0");
    if (sum > chance::kGreatest)
      return fail(v, pointer, "the weights of a law add up to " + std::to_string(chance::kGreatest) + " at most");
    if (!scaled) std::sort(law.weights.begin(), law.weights.end(), [](const Weight& a, const Weight& b) { return a.of < b.of; });
    return true;
  }

  bool chance(const Value& v, const std::string& pointer, Chance& out) {
    const auto read = v.type == Value::Type::String ? detail::parseChance(v.text) : std::nullopt;
    if (!read)
      return fail(v, pointer, "a chance is a string such as \"1/3\", from \"0/1\" to \"1/1\", with whole numbers up to 2147483647");
    out = *read;
    return true;
  }

  bool again(const Value& v, const std::string& pointer, Law::Again& out) {
    const auto known = std::find(detail::kAgainNames.begin(), detail::kAgainNames.end(), v.type == Value::Type::String ? v.text : "");
    if (known == detail::kAgainNames.end())
      return fail(v, pointer, "again is \"repeat\", to play the same each time, or \"redraw\", to draw anew each time");
    out = static_cast<Law::Again>(known - detail::kAgainNames.begin());
    return true;
  }

  // `inPassage`: whether the statement stands in a passage, which can play again.
  bool law(const Value& statement, std::size_t index, const std::string& at, bool metered, bool inPassage, std::vector<Law>& laws) {
    const std::string pointer = at + "/law";
    const Value& v = statement.members[0].value;
    if (v.type != Value::Type::Object) return fail(v, pointer, "a law is an object");
    if (!(version >= 9
              ? inPassage ? keys(v, pointer, {"lane", "keep", "voice", "pitch", "length", "dynamic", "in", "from", "origin", "then", "to", "span", "loop", "again", "like"}, "a law")
                          : keys(v, pointer, {"lane", "keep", "voice", "pitch", "length", "dynamic", "in", "from", "origin", "then", "to", "span", "loop"}, "a law")
          : version >= 7
              ? inPassage ? keys(v, pointer, {"lane", "keep", "voice", "pitch", "length", "dynamic", "in", "from", "then", "to", "span", "loop", "again", "like"}, "a law")
                          : keys(v, pointer, {"lane", "keep", "voice", "pitch", "length", "dynamic", "in", "from", "then", "to", "span", "loop"}, "a law")
          : version >= 6
              ? inPassage ? keys(v, pointer, {"lane", "keep", "voice", "pitch", "length", "dynamic", "in", "from", "loop", "again", "like"}, "a law")
                          : keys(v, pointer, {"lane", "keep", "voice", "pitch", "length", "dynamic", "in", "from", "loop"}, "a law")
          : inPassage ? keys(v, pointer, {"lane", "keep", "voice", "pitch", "in", "loop", "again"}, "a law")
                      : keys(v, pointer, {"lane", "keep", "voice", "pitch", "in", "loop"}, "a law"))) {
      if (!inPassage && version >= 6 && problem.pointer == child(pointer, "like"))
        problem.reason = "like goes with a law in a passage: these statements are not a passage, and draw like none";
      if (!inPassage && problem.pointer == child(pointer, "again"))
        problem.reason = "again goes with a law in a passage: these statements are not a passage, and nothing plays them again";
      return false;
    }
    const Value* lane = find(v, "lane");
    std::size_t kinds = 0;
    Law l;
    for (std::size_t i = 0; i < detail::kLawNames.size(); ++i) {
      if (!find(v, detail::kLawNames[i])) continue;
      l.kind = static_cast<Law::Kind>(i);
      ++kinds;
    }
    if (!lane || kinds != 1) return fail(v, pointer, version >= 6 ? "a law needs a lane, and one of keep, voice, pitch, length and dynamic" : "a law needs a lane, and one of keep, voice and pitch");
    if (find(v, "in") && l.kind != Law::Kind::Keep) return fail(v, pointer, "in goes with keep alone");
    const Value* span = find(v, "span");
    if ((find(v, "to") || span) && l.kind != Law::Kind::Keep) return fail(v, pointer, "to and span go with keep alone");
    if ((find(v, "to") != nullptr) != (span != nullptr))
      return fail(v, pointer, span ? "a chance moves over a span to another: add \"to\", a chance" : "a chance moves to another over a span: add \"span\", such as [0, 8], in bars");
    if (find(v, "from") && l.kind != Law::Kind::Pitch) return fail(v, pointer, "from goes with pitch alone");
    if (find(v, "then") && l.kind != Law::Kind::Pitch) return fail(v, pointer, "then goes with pitch alone");
    if (inPassage && !find(v, "again"))
      return fail(v, pointer,
                  "a law in a passage says what happens when the passage plays again: \"again\": \"repeat\" plays the same each time, and "
                  "\"again\": \"redraw\" draws anew each time");
    if (!seeded)
      return fail(v, pointer, "a law draws from the document's seed: add \"seed\", an integer, beside schemaVersion");
    if (!declaredLane(*lane, child(pointer, "lane"))) return false;
    if (l.kind != Law::Kind::Keep && !has(detail::drawnBy(l.kind), *lane, child(pointer, "lane"))) return false;
    l.statement = index;
    l.lane = lane->text;
    l.at = position(v);
    for (const Member& m : v.members) {
      const std::string where = child(pointer, m.key);
      if (m.key == "keep") {
        if (!chance(m.value, where, l.keep)) return false;
      } else if (m.key == "to") {
        if (!chance(m.value, where, l.to.emplace())) return false;
      } else if (m.key == "span") {
        if (!spanOf(m.value, where, l.span.emplace())) return false;
        if (!metered) return fail(m.value, where, "there is no meter to say how long a bar is");
      } else if (m.key == "in") {
        if (!accentItem(m.value, where, l.in.emplace())) return false;
      } else if (m.key == "loop") {
        if (!bars(m.value, where, l.loop.emplace())) return false;
        if (!metered) return fail(*find(m.value, "bars"), child(where, "bars"), "there is no meter to say how long a bar is");
      } else if (m.key == "again") {
        if (!again(m.value, where, l.again.emplace())) return false;
      } else if (m.key == "from") {
        if (!scale(m.value, where, l.from, l.fromAt)) return false;
      } else if (m.key == "then") {
        if (!then(m.value, where, "from", metered, l.lane, l.then)) return false;
      } else if (m.key == "origin") {
        const Value* weights = find(v, "pitch");
        const bool byPattern = weights && weights->type == Value::Type::Object && find(*weights, "where");
        if (!countedFrom(m.value, where, l.lane, find(v, "from") || find(v, "then") || byPattern, l.origin)) return false;
      } else if (m.key == "like") {
        if (m.value.type != Value::Type::String || !passageNames.count(m.value.text))
          return fail(m.value, where, "like names a passage of the document, whose draws the law then has");
        l.like = m.value.text;
      } else if (m.key != "lane" && !weights(m.value, where, find(v, "from") != nullptr, l)) {
        return false;
      }
    }
    const std::string kind = detail::kLawNames[static_cast<std::size_t>(l.kind)];
    if (l.kind == Law::Kind::Keep ? !drawn.insert(l.lane).second : !chosen.emplace(l.lane, detail::drawnBy(l.kind)).second)
      return fail(statement, at, "a lane has at most one law with " + kind +
                                     (l.kind == Law::Kind::Keep ? "" : ", or a " + kind + " statement in its place") + ": " + l.lane);
    laws.push_back(std::move(l));
    return true;
  }

  // A length of a process or of a law's loop, as {"bars": n}.
  bool bars(const Value& v, const std::string& pointer, std::int64_t& out) {
    if (v.type != Value::Type::Object) return fail(v, pointer, "a length is an object such as {\"bars\": 2}");
    if (!keys(v, pointer, {"bars"}, "a length")) return false;
    const Value* bars = find(v, "bars");
    if (!bars) return fail(v, pointer, "a length is an object such as {\"bars\": 2}");
    return count(*bars, child(pointer, "bars"), out);
  }

  // `metered`: whether a meter is in force where the statement stands.
  bool process(const Value& statement, std::size_t index, const std::string& at, bool metered,
               std::vector<Process>& processes) {
    const Value& v = statement.members[0].value;
    const std::string pointer = at + "/process";
    if (v.type != Value::Type::Object) return fail(v, pointer, "a process is an object");
    const Value* type = find(v, "type");
    if (!type) return fail(v, pointer, "a process needs a type");
    const std::string name = type->type == Value::Type::String ? type->text : "";
    for (const char* reserved : kReservedProcesses) {
      if (name != reserved) continue;
      unsupport(v, pointer, name);
      return true;
    }
    const auto known = std::find(detail::kProcessNames.begin(), detail::kProcessNames.end(), name);
    if (known == detail::kProcessNames.end())
      return fail(*type, child(pointer, "type"), "not a type of process");
    Process p;
    p.type = static_cast<Process::Type>(known - detail::kProcessNames.begin());
    p.statement = index;
    p.at = position(v);
    if (!(p.type == Process::Type::Break ? silence(v, pointer, metered, p)
                                         : change(statement, at, pointer, metered, p)))
      return false;
    processes.push_back(std::move(p));
    return true;
  }

  // The rest of a construction, a reduction or a shift.
  bool change(const Value& statement, const std::string& at, const std::string& pointer,
              bool metered, Process& p) {
    const Value& v = statement.members[0].value;
    const bool shift = p.type == Process::Type::PhaseShiftLock;
    if (!(shift ? keys(v, pointer, {"type", "lane", "span", "offset"}, "a phase-shift-lock")
                : keys(v, pointer, {"type", "lane", "span"}, "a construction or a reduction")))
      return false;
    const Value* span = find(v, "span");
    if (!find(v, "lane") || !span) return fail(v, pointer, "a process needs a lane and a span");
    if (shift && !find(v, "offset")) return fail(v, pointer, "a phase-shift-lock needs an offset");
    for (const Member& m : v.members) {
      const std::string where = child(pointer, m.key);
      if (m.key == "lane") {
        if (!declaredLane(m.value, where)) return false;
        p.lanes = {m.value.text};
      } else if (m.key == "span") {
        Span read;
        if (!spanOf(m.value, where, read)) return false;
        p.from = read.from;
        p.to = read.to;
      } else if (m.key == "offset") {
        if (m.value.type != Value::Type::Integer)
          return fail(m.value, where, "an offset is an integer, a number of the lane's pulses");
        p.offset = m.value.integer;
      }
    }
    if (!metered)
      return fail(*span, child(pointer, "span"), "there is no meter to say how long a bar is");
    auto& taken = spans[{p.lanes[0], shift}];
    const auto next = taken.lower_bound(p.from);  // the first that starts no earlier
    if ((next != taken.end() && next->first < p.to) ||
        (next != taken.begin() && std::prev(next)->second > p.from))
      return fail(statement, at, "the span overlaps another of lane " + p.lanes[0]);
    taken.emplace_hint(next, p.from, p.to);
    return true;
  }

  bool spanOf(const Value& v, const std::string& pointer, Span& out) {
    if (v.type != Value::Type::Array || v.items.size() != 2)
      return fail(v, pointer, "a span is an array of two numbers of bars");
    for (std::size_t i = 0; i < 2; ++i) {
      const Value& item = v.items[i];
      if (item.type != Value::Type::Integer || (i == 0 && item.integer < 0))
        return fail(item, pointer + "/" + std::to_string(i),
                    "a span starts and ends at an integer of 0 or more");
      (i == 0 ? out.from : out.to) = item.integer;
    }
    if (out.to <= out.from) return fail(v, pointer, "a span ends after it starts");
    return true;
  }

  bool declaredLane(const Value& v, const std::string& pointer) {
    if (v.type != Value::Type::String) return fail(v, pointer, "a lane is named by a string");
    if (!declared.count(v.text)) return fail(v, pointer, "undeclared lane: " + v.text);
    return true;
  }

  // The rest of a break.
  bool silence(const Value& v, const std::string& pointer, bool metered, Process& p) {
    if (!keys(v, pointer, {"type", "lanes", "every", "length"}, "a break")) return false;
    const Value* every = find(v, "every");
    const Value* length = find(v, "length");
    if (!find(v, "lanes") || !every || !length)
      return fail(v, pointer, "a break needs lanes, every and length");
    for (const Member& m : v.members) {
      const std::string where = child(pointer, m.key);
      if (m.key == "every" || m.key == "length") {
        if (!bars(m.value, where, m.key == "every" ? p.every : p.length)) return false;
      } else if (m.key == "lanes") {
        if (!lanesOf(m.value, where, p.lanes)) return false;
      }
    }
    if (!metered)
      return fail(*find(*every, "bars"), child(child(pointer, "every"), "bars"),
                  "there is no meter to say how long a bar is");
    if (p.length >= p.every)
      return fail(*length, child(pointer, "length"), "a break is shorter than what it repeats in");
    return true;
  }

  // A list, not empty, of different declared lanes.
  bool lanesOf(const Value& v, const std::string& pointer, std::vector<std::string>& out) {
    if (v.type != Value::Type::Array || v.items.empty())
      return fail(v, pointer, "lanes is an array of at least one lane");
    std::set<std::string> named;
    for (std::size_t i = 0; i < v.items.size(); ++i) {
      const Value& item = v.items[i];
      const std::string at = pointer + "/" + std::to_string(i);
      if (!declaredLane(item, at)) return false;
      if (!named.insert(item.text).second)
        return fail(item, at, "a process names a lane once: " + item.text);
      out.push_back(item.text);
    }
    return true;
  }

  bool statement(const Value& statement, std::size_t index, const std::string& at,
                 bool metered, std::vector<Play>& plays,
                 std::vector<Process>& processes, std::vector<Choice>& choices, std::vector<Law>& laws, bool inPassage) {
    const std::initializer_list<Reserved> reserved = {
        {"role", "role"},       {"relation", "relation"}, {"section", "section"},
        {"require", "require"}, {"prefer", "prefer"},     {"lock", "lock"},
        {"law", "law"},         {"process", "process"}};
    if (!(version >= 6   ? keys(statement, at, {"play", "process", "voice", "pitch", "law", "length", "dynamic"}, "a statement", reserved)
          : version >= 5 ? keys(statement, at, {"play", "process", "voice", "pitch", "law"}, "a statement", reserved)
          : version >= 4 ? keys(statement, at, {"play", "process", "voice", "pitch"}, "a statement", reserved)
          : version >= 3 ? keys(statement, at, {"play", "process"}, "a statement", reserved)
                       : keys(statement, at, {"play"}, "a statement", reserved)))
      return false;
    if (statement.members.size() != 1) return fail(statement, at, "a statement has exactly one key");
    const Member& only = statement.members[0];
    if (only.key == "play") return play(statement, index, at, metered, plays);
    if (std::find(detail::kChoiceNames.begin(), detail::kChoiceNames.end(), only.key) != detail::kChoiceNames.end()) return choice(statement, index, at, metered, choices);
    if (only.key == "law" && version >= 5) return law(statement, index, at, metered, inPassage, laws);
    if (only.key == "process" && version >= 3)
      return process(statement, index, at, metered, processes);
    return true;  // reserved: reported by keys()
  }

  bool play(const Value& statement, std::size_t index, const std::string& at, bool metered,
            std::vector<Play>& plays) {
    const std::string pointer = at + "/play";
    const Value& v = statement.members[0].value;
    if (!(version >= 7 ? keys(v, pointer, {"lane", "pattern", "accent", "then"}, "play")
                       : keys(v, pointer, {"lane", "pattern", "accent"}, "play")))
      return false;
    if (!find(v, "lane") || !find(v, "pattern"))
      return fail(v, pointer, "a play needs a lane and a pattern");
    Play p{index, "", Pattern::ref("x"), {}};
    p.at = position(v);
    std::optional<Pattern> pattern;
    const std::size_t reportedBefore = unsupported.size();
    for (const Member& m : v.members) {
      const std::string where = child(pointer, m.key);
      if (m.key == "lane") {
        if (m.value.type != Value::Type::String)
          return fail(m.value, where, "a lane is named by a string");
        if (!declared.count(m.value.text)) return fail(m.value, where, "undeclared lane: " + m.value.text);
        if (!played.insert(m.value.text).second)
          return fail(statement, at, "a lane has at most one play: " + m.value.text);
        p.lane = m.value.text;
      } else if (m.key == "pattern") {
        p.patternAt = position(m.value);
        if (!expression(m.value, where, pattern)) return false;
      } else if (m.key == "then") {
        if (!then(m.value, where, "pattern", metered, p.lane, p.then)) return false;
      } else {
        if (!accent(m.value, where, p)) return false;
      }
    }
    // A reserved construct in this play: the lane is played, but there is no
    // play to record, and the document is refused.
    if (unsupported.size() != reportedBefore) return true;
    p.pattern = std::move(*pattern);
    plays.push_back(std::move(p));
    return true;
  }

  // The statements of a document or of one passage, in which a lane has one play.
  bool statements(const Value& v, const std::string& pointer, bool metered,
                  std::vector<Play>& plays, std::vector<Process>& processes,
                  std::vector<Choice>& choices, std::vector<Law>& laws, bool inPassage) {
    if (v.type != Value::Type::Array) return fail(v, pointer, "statements is an array");
    played.clear();
    chosen.clear();
    drawn.clear();
    spans.clear();
    for (std::size_t i = 0; i < v.items.size(); ++i)
      if (!statement(v.items[i], i, pointer + "/" + std::to_string(i), metered, plays,
                     processes, choices, laws, inPassage))
        return false;
    return true;
  }

  bool passages(const Value& v, bool documentMeter, Document& doc) {
    if (v.type != Value::Type::Object) return fail(v, "/passages", "passages is an object");
    for (const Member& m : v.members)
      if (!isName(m.key))
        return fail(m.value, child("/passages", m.key), "not a passage name: " + m.key);
    for (const Member& m : v.members) passageNames.insert(m.key);
    for (const Member& m : v.members) {
      const std::string at = child("/passages", m.key);
      if (!(doc.version >= 4 ? keys(m.value, at, {"meter", "statements", "comment"}, "a passage")
                             : keys(m.value, at, {"meter", "statements"}, "a passage")))
        return false;
      if (!find(m.value, "statements")) return fail(m.value, at, "a passage needs statements");
      Passage passage;
      passage.name = m.key;
      passage.at = position(m.value);
      for (const Member& part : m.value.members) {
        const std::string where = child(at, part.key);
        if (!(part.key == "meter"     ? meter(part.value, where, passage.meter)
              : part.key == "comment" ? text(part.value, where, passage.comment)
                                      : statements(part.value, where, documentMeter || find(m.value, "meter"),
                                               passage.plays, passage.processes, passage.choices, passage.laws, true)))
          return false;
      }
      doc.passages.push_back(std::move(passage));
    }
    return true;
  }

  bool count(const Value& v, const std::string& pointer, std::int64_t& out) {
    if (v.type != Value::Type::Integer || v.integer < 1)
      return fail(v, pointer, "a length is an integer of at least 1");
    out = v.integer;
    return true;
  }

  // `metered` holds each declared passage, and whether a meter is in force in it.
  bool entry(const Value& v, const std::string& at, const std::map<std::string, bool>& metered,
             Document& doc) {
    if (!(version >= 8 ? keys(v, at, {"passage", "bars", "pulses", "of", "length", "times"}, "an entry")
                       : keys(v, at, {"passage", "bars", "pulses", "of"}, "an entry")))
      return false;
    if (!find(v, "passage")) return fail(v, at, "an entry names a passage");
    const Value* bars = find(v, "bars");
    const bool pulses = find(v, "pulses"), of = find(v, "of"), length = find(v, "length");
    if (bars || length ? (bars && length) || pulses || of : !pulses || !of)
      return fail(v, at, version >= 8 ? "an entry has one of bars, length, or pulses and of" : "an entry has either bars, or pulses and of");
    Entry entry;
    entry.at = position(v);
    for (const Member& m : v.members) {
      const std::string where = child(at, m.key);
      if (m.key == "bars" || m.key == "pulses") {
        if (!count(m.value, where, entry.count)) return false;
        continue;
      }
      if (m.key == "times") {
        if (m.value.type != Value::Type::Integer || m.value.integer < 1)
          return fail(m.value, where, "times is how often the entry is played, an integer of at least 1");
        entry.times = m.value.integer;
        continue;
      }
      if (m.key == "length") {
        if (m.value.type == Value::Type::String) entry.length = detail::parsePulse(m.value.text);
        if (!entry.length)
          return fail(m.value, where, "a length is \"p/q\" of a whole note, two integers of at least 1, such as \"13/2\" or \"6/1\"");
        continue;
      }
      const bool isPassage = m.key == "passage";
      if (m.value.type != Value::Type::String)
        return fail(m.value, where, isPassage ? "a passage is named by a string"
                                              : "a lane is named by a string");
      if (isPassage ? !metered.count(m.value.text) : !declared.count(m.value.text))
        return fail(m.value, where,
                    (isPassage ? "undeclared passage: " : "undeclared lane: ") + m.value.text);
      (isPassage ? entry.passage : entry.of) = m.value.text;
    }
    if (bars && !metered.at(entry.passage))
      return fail(*bars, child(at, "bars"), "there is no meter to say how long a bar is");
    doc.arrangement.push_back(std::move(entry));
    return true;
  }

  bool arrangement(const Value& v, bool documentMeter, const Value& passages, Document& doc) {
    if (v.type != Value::Type::Array || v.items.empty())
      return fail(v, "/arrangement", "an arrangement is an array of at least one entry");
    std::map<std::string, bool> metered;
    for (const Member& m : passages.members)
      metered.emplace(m.key, documentMeter || find(m.value, "meter"));
    for (std::size_t i = 0; i < v.items.size(); ++i)
      if (!entry(v.items[i], "/arrangement/" + std::to_string(i), metered, doc)) return false;
    return true;
  }

  // One item of a row: whether a cell was read, or `null`, which leaves `out` empty.
  bool cell(const Value& v, const std::string& pointer, std::optional<Grid::Cell>& out) {
    if (v.type == Value::Type::Null) return true;
    Grid::Cell& made = out.emplace();
    if (v.type == Value::Type::String) return chance(v, pointer, made.keep);
    if (v.type != Value::Type::Array || v.items.size() != 2)
      return fail(v, pointer, "a cell is a chance such as \"1/3\", two to move between, or null");
    return chance(v.items[0], pointer + "/0", made.keep) && chance(v.items[1], pointer + "/1", made.to.emplace());
  }

  // `doc` has its passages and its arrangement, if it is to have any.
  bool grid(const Value& v, Document& doc) {
    if (doc.arrangement.empty())
      return fail(v, "/grid", "a grid has a cell for each entry of an arrangement, and this document has statements");
    if (v.type != Value::Type::Object) return fail(v, "/grid", "a grid is an object");
    if (!keys(v, "/grid", {"again", "keep"}, "a grid")) return false;
    if (!find(v, "again") || !find(v, "keep"))
      return fail(v, "/grid", "a grid needs keep, its rows, and again, which says what happens when a passage plays again: \"repeat\" or \"redraw\"");
    if (!seeded)
      return fail(v, "/grid", "a grid draws from the document's seed: add \"seed\", an integer, beside schemaVersion");
    Grid& made = doc.grid.emplace();
    made.at = position(v);
    std::set<std::pair<std::string_view, std::string_view>> kept;  // each passage, and the lanes whose hits a law of it keeps
    for (const Passage& passage : doc.passages)
      for (const Law& law : passage.laws)
        if (law.kind == Law::Kind::Keep) kept.emplace(passage.name, law.lane);
    // How many sections there are, up to a number that no row reaches.
    constexpr std::uint64_t kMost = std::numeric_limits<std::uint64_t>::max();
    std::uint64_t sections = 0;
    bool counted = false;
    for (const Entry& entry : doc.arrangement) {
      const auto times = static_cast<std::uint64_t>(entry.times);
      sections = times > kMost - sections ? kMost : sections + times;
      counted = counted || times > 1;
    }
    for (const Member& m : v.members) {
      if (m.key == "again") {
        if (!again(m.value, "/grid/again", made.again)) return false;
        continue;
      }
      if (m.value.type != Value::Type::Object) return fail(m.value, "/grid/keep", "keep has a row for each lane it names, by name");
      for (const Member& row : m.value.members) {
        const std::string where = child("/grid/keep", row.key);
        if (!declared.count(row.key)) return fail(row.value, where, "undeclared lane: " + row.key);
        if (row.value.type != Value::Type::Array || row.value.items.size() != sections) {
          const std::string all = sections == kMost ? "too many to give each one" : std::to_string(sections);
          return fail(row.value, where, counted
                          ? "a row is an array with a cell for each section of the arrangement, counting an entry with times as that many: " + all
                          : "a row is an array with a cell for each entry of the arrangement, which has " + all);
        }
        Grid::Row& into = made.rows.emplace_back();
        into.lane = row.key;
        into.cells.resize(row.value.items.size());
        auto entry = doc.arrangement.begin();
        std::int64_t before = 0;  // sections of `entry` that are done
        for (std::size_t i = 0; i < into.cells.size(); ++i, ++before) {
          if (before == entry->times) ++entry, before = 0;
          const std::string at = where + "/" + std::to_string(i);
          if (!cell(row.value.items[i], at, into.cells[i])) return false;
          if (into.cells[i] && kept.count({entry->passage, row.key}))
            return fail(row.value.items[i], at,
                        "passage '" + entry->passage + "' has a law with keep for lane '" + row.key + "' already: use null here, or take the law away");
        }
      }
    }
    return true;
  }

  bool document(const Value& root, Document& doc) {
    if (root.type != Value::Type::Object) return fail(root, "", "the document is an object");
    const Value* given = find(root, "schemaVersion");
    if (!given) return fail(root, "", "schemaVersion is required");
    if (given->type != Value::Type::Integer || given->integer < 1)
      return fail(*given, "/schemaVersion", "schemaVersion is an integer, 1 or greater");
    if (given->integer > kNewestVersion) {  // a newer version: nothing else is known about it
      unsupport(*given, "/schemaVersion", "schemaVersion " + std::to_string(given->integer));
      return false;
    }
    doc.version = version = given->integer;
    seeded = find(root, "seed") != nullptr;
    const std::initializer_list<Reserved> reserved = {{"style", "style"}, {"hints", "hints"}};
    if (!(doc.version == 1
              ? keys(root, "", {"schemaVersion", "ensemble", "patterns", "statements"},
                     "the document", reserved)
          : doc.version < 4
              ? keys(root, "", {"schemaVersion", "ensemble", "patterns", "meter", "statements",
                                "passages", "arrangement"},
                     "the document", reserved)
          : doc.version < 5
              ? keys(root, "", {"schemaVersion", "ensemble", "patterns", "meter", "statements",
                                "passages", "arrangement", "title", "comment"},
                     "the document", reserved)
          : doc.version < 7
              ? keys(root, "", {"schemaVersion", "ensemble", "patterns", "meter", "statements",
                                "passages", "arrangement", "title", "comment", "seed"},
                     "the document", reserved)
              : keys(root, "", {"schemaVersion", "ensemble", "patterns", "meter", "statements",
                                "passages", "arrangement", "title", "comment", "seed", "grid"},
                     "the document", reserved)))
      return false;
    const Value* ens = find(root, "ensemble");
    if (!ens) return fail(root, "", "ensemble is required");
    const Value* stmts = find(root, "statements");
    const Value* parts = find(root, "passages");
    const Value* order = find(root, "arrangement");
    const Value* cells = find(root, "grid");
    if (stmts ? parts || order : !parts || !order)
      return fail(root, "",
                  doc.version == 1 ? "statements is required"
                                   : "a document has either statements, or passages and an "
                                     "arrangement");
    if (const Value* title = find(root, "title"))
      if (!text(*title, "/title", doc.title)) return false;
    if (const Value* comment = find(root, "comment"))
      if (!text(*comment, "/comment", doc.comment)) return false;
    if (const Value* seed = find(root, "seed")) {
      if (seed->type != Value::Type::Integer || seed->integer < 0 || seed->integer > kGreatestSeed)
        return fail(*seed, "/seed", "a seed is an integer from 0 to " + std::to_string(kGreatestSeed));
      doc.seed = seed->integer;
    }
    if (!ensemble(*ens, doc)) return false;
    if (const Value* pats = find(root, "patterns"))
      if (!patterns(*pats, doc)) return false;
    if (const Value* m = find(root, "meter"))
      if (!meter(*m, "/meter", doc.meter)) return false;
    // Under an arrangement a lane is silent where no play names it, so none is
    // unconstrained.
    const bool metered = find(root, "meter") != nullptr;
    if (!stmts)
      return passages(*parts, metered, doc) && arrangement(*order, metered, *parts, doc) && (!cells || grid(*cells, doc));
    if (!statements(*stmts, "/statements", metered, doc.plays, doc.processes, doc.choices, doc.laws, false))
      return false;
    if (cells) return grid(*cells, doc);  // which refuses it
    // A lane no play names accepts any performance (§1), and choosing one needs a search.
    for (const Member& m : find(*ens, "lanes")->members)
      if (!played.count(m.key)) {
        unsupport(m.value, child("/ensemble/lanes", m.key), "unconstrained lane");
        unsupported.back().reason =
            "lane '" + m.key + "' has no play statement, so nothing says what it plays";
      }
    return true;
  }
};

}  // namespace

std::string noteName(std::int32_t semitones) {
  static constexpr const char* kNames[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
  const std::int32_t place = semitones + 48;  // from C0
  const std::int32_t within = (place % 12 + 12) % 12;
  return kNames[within] + std::to_string((place - within) / 12);
}

std::string toString(Dynamic dynamic) { return detail::kDynamicNames[static_cast<std::size_t>(dynamic)]; }

std::string toString(const Pulse& pulse) {
  return std::to_string(pulse.num) + "/" + std::to_string(pulse.den);
}

std::variant<Document, std::vector<Problem>> read(std::string_view text) {
  auto parsed = json::parse(text);
  if (auto* err = std::get_if<json::ParseError>(&parsed)) {
    Problem p;
    p.kind = Problem::Kind::Malformed;
    p.pointer = err->pointer;
    p.line = err->line;
    p.column = err->column;
    p.reason = err->reason;
    return std::vector<Problem>{std::move(p)};
  }
  Reader reader;
  Document doc;
  const bool ok = reader.document(std::get<Value>(parsed), doc);
  if (reader.failed) return std::vector<Problem>{std::move(reader.problem)};
  if (!ok || !reader.unsupported.empty()) {
    // Reserved constructs, in the order they appear in the text.
    std::stable_sort(reader.unsupported.begin(), reader.unsupported.end(),
                     [](const Problem& a, const Problem& b) {
                       return a.line != b.line ? a.line < b.line : a.column < b.column;
                     });
    return std::move(reader.unsupported);
  }
  return doc;
}

}  // namespace groovespec
