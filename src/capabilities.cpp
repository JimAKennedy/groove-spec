// SPDX-License-Identifier: Apache-2.0
#include "groovespec/capabilities.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

#include "check.h"
#include "expression.h"
#include "json.h"

namespace groovespec {
namespace {

// Distinct operators, in the order first met.
using Operators = std::vector<Pattern::Op>;

void add(Operators& to, Pattern::Op op) {
  if (std::find(to.begin(), to.end(), op) == to.end()) to.push_back(op);
}

// Adds the operators of `p` to `to` in the order first met, depth-first and left to
// right, a `ref` counting as `ref` and then as the operators of its target. A name
// met again adds nothing new, so `ofNames`, one short list for each name, stands for
// reading every name it reaches. Recursion is over one expression only.
void addOperators(const Pattern& p, const std::unordered_map<std::string, Operators>& ofNames,
                  Operators& to) {
  add(to, p.op());
  if (p.op() == Pattern::Op::Ref) {
    for (Pattern::Op op : ofNames.at(p.name())) add(to, op);
  }
  for (const Pattern& part : p.operands()) addOperators(part, ofNames, to);
}

// A meter in force, and each of its levels in its own pulse.
struct MeterInForce {
  const Meter* written = nullptr;  // null when there is none
  std::vector<Onsets> levels;
  EvaluatedMeter evaluated = {};
};

std::optional<detail::LocatedError> evaluateMeter(const Meter& meter, const std::string& pointer,
                                                  Evaluator& evaluator, MeterInForce& out) {
  out.written = &meter;
  out.evaluated.pulse = meter.pulse;
  for (std::size_t i = 0; i < meter.levels.size(); ++i) {
    const MeterLevel& level = meter.levels[i];
    const std::string at =
        meter.shortForm ? pointer : pointer + "/levels/" + std::to_string(i) + "/pattern";
    auto onsets = evaluator.evaluate(level.pattern);
    if (auto* e = std::get_if<Error>(&onsets))
      return detail::LocatedError{std::move(*e), at, level.at};
    if (level.name == "bar") {
      const Onsets bar = reduce(std::get<Onsets>(onsets));
      if (bar.pulses != std::vector<std::int64_t>{0}) {
        Error e;
        e.message = "the level 'bar' must be every so many pulses, counted from pulse 0";
        return detail::LocatedError{std::move(e), at, level.at};
      }
      out.evaluated.bar = bar.period;
    }
    out.levels.push_back(std::get<Onsets>(std::move(onsets)));
  }
  auto weights = evaluator.weights(out.levels);
  if (auto* e = std::get_if<Error>(&weights))
    return detail::LocatedError{std::move(*e), pointer, meter.at};
  out.evaluated.weights = std::get<std::vector<std::int64_t>>(std::move(weights));
  return std::nullopt;
}

// The pulses of a lane that `accent` holds.
Result<Onsets> evaluateAccent(const Accent& accent, const MeterInForce& meter, Pulse lane,
                              Evaluator& evaluator) {
  if (accent.pattern) return evaluator.evaluate(*accent.pattern);
  if (meter.written) {
    for (std::size_t i = 0; i < meter.levels.size(); ++i)
      if (meter.written->levels[i].name == accent.level)
        return evaluator.inLanePulses(meter.levels[i], meter.written->pulse, lane);
  }
  Error e;
  e.kind = Error::Kind::UnknownName;
  e.name = accent.level;
  e.message = meter.written ? "the meter has no level named '" + accent.level + "'"
                            : "there is no meter to have a level named '" + accent.level + "'";
  return e;
}

using LanePulses = std::unordered_map<std::string, Pulse>;

std::optional<detail::LocatedError> evaluatePlays(const std::vector<Play>& plays,
                                                  const std::string& pointer,
                                                  const LanePulses& pulses,
                                                  const MeterInForce& meter, Evaluator& evaluator,
                                                  std::vector<Hits>& out) {
  out.reserve(plays.size());
  for (const Play& play : plays) {
    const std::string base = pointer + "/statements/" + std::to_string(play.statement) + "/play";
    auto hits = evaluator.evaluate(play.pattern);
    if (auto* e = std::get_if<Error>(&hits))
      return detail::LocatedError{std::move(*e), base + "/pattern", play.patternAt};
    // A play on an undeclared lane cannot come from `read`, so the lane is found.
    const auto pulse = pulses.find(play.lane);
    std::vector<Onsets> accents;
    for (std::size_t i = 0; i < play.accents.size(); ++i) {
      auto accent = evaluateAccent(play.accents[i], meter,
                                   pulse != pulses.end() ? pulse->second : Pulse{1, 1}, evaluator);
      if (auto* e = std::get_if<Error>(&accent))
        return detail::LocatedError{
            std::move(*e), base + "/accent" + (play.accentIsList ? "/" + std::to_string(i) : ""),
            play.accents[i].at};
      accents.push_back(std::get<Onsets>(std::move(accent)));
    }
    auto lane = evaluator.lane(std::get<Onsets>(hits), accents);
    if (auto* e = std::get_if<Error>(&lane))
      return detail::LocatedError{std::move(*e), base, play.at};
    out.push_back(std::get<Hits>(std::move(lane)));
  }
  return std::nullopt;
}

LanePulses pulsesOf(const Document& doc) {
  LanePulses pulses;
  for (const Lane& lane : doc.lanes) pulses.emplace(lane.name, lane.pulse);
  return pulses;
}

}  // namespace

namespace detail {

std::variant<EvaluatedDocument, LocatedError> evaluateDocument(const Document& doc,
                                                               Evaluator& evaluator) {
  EvaluatedDocument out;
  MeterInForce meter;
  if (doc.meter) {
    if (auto e = evaluateMeter(*doc.meter, "/meter", evaluator, meter)) return *std::move(e);
    out.meter = meter.evaluated;
  }
  if (auto e = evaluatePlays(doc.plays, "", pulsesOf(doc), meter, evaluator, out.lanes))
    return *std::move(e);
  for (std::size_t i = 0; i < doc.patternOrder.size(); ++i) {
    const std::string& name = doc.patternOrder[i];
    if (auto e = evaluator.evaluateName(name)) {
      // A Document built in code may leave the positions out.
      const Position at = i < doc.patternsAt.size() ? doc.patternsAt[i] : Position{};
      return LocatedError{std::move(*e), "/patterns/" + json::pointerToken(name), at};
    }
  }
  return out;
}

std::vector<Missing> missingFrom(const Document& doc, const Capabilities& caps,
                                 const std::vector<Hits>& lanes, const Evaluator& evaluator) {
  std::vector<Missing> missing;
  const auto laneCount = static_cast<std::int64_t>(doc.lanes.size());
  if (caps.maxLanes && laneCount > *caps.maxLanes)
    missing.push_back(Missing{std::nullopt, "", "lanes", "", laneCount, *caps.maxLanes});

  // Each name comes after the names it refers to, so their lists are ready.
  std::unordered_map<std::string, Operators> ofNames;
  for (const std::string& name : evaluator.evaluatedNames()) {
    Operators ops;
    addOperators(doc.patterns.at(name), ofNames, ops);
    ofNames.emplace(name, std::move(ops));
  }
  const LanePulses pulses = pulsesOf(doc);

  for (std::size_t i = 0; i < doc.plays.size(); ++i) {
    const Play& p = doc.plays[i];
    Operators used;
    addOperators(p.pattern, ofNames, used);
    for (const Accent& accent : p.accents)
      if (accent.pattern) addOperators(*accent.pattern, ofNames, used);
    for (Pattern::Op op : used) {
      const std::string name = kOperatorNames[static_cast<std::size_t>(op)];
      if (!caps.operators.count(name))
        missing.push_back(Missing{p.statement, p.lane, "operator", name, 0, 0});
    }

    const auto levels = static_cast<std::int64_t>(p.accents.size());
    if (levels > 0 && !caps.accent)
      missing.push_back(Missing{p.statement, p.lane, "accent", "", 0, 0});
    else if (levels > 0 && levels > caps.accentLevels)
      missing.push_back(
          Missing{p.statement, p.lane, "accent-levels", "", levels, caps.accentLevels});

    // A play on an undeclared lane cannot come from `read`, so the lane is found.
    const auto pulse = pulses.find(p.lane);
    if (caps.pulses && pulse != pulses.end() &&
        std::find(caps.pulses->begin(), caps.pulses->end(), pulse->second) == caps.pulses->end())
      missing.push_back(Missing{p.statement, p.lane, "pulse", toString(pulse->second), 0, 0});

    if (caps.maxPeriod) {
      const std::int64_t period = reduce(lanes[i]).onsets.period;
      if (period > *caps.maxPeriod)
        missing.push_back(Missing{p.statement, p.lane, "period", "", period, *caps.maxPeriod});
    }
  }
  return missing;
}

}  // namespace detail

Result<std::vector<Missing>> check(const Document& doc, const Capabilities& caps, Limits limits) {
  Evaluator evaluator(doc.patterns, limits);
  auto evaluated = detail::evaluateDocument(doc, evaluator);
  if (auto* e = std::get_if<detail::LocatedError>(&evaluated)) return std::move(e->error);
  return detail::missingFrom(doc, caps, std::get<detail::EvaluatedDocument>(evaluated).lanes,
                             evaluator);
}

std::string describe(const Missing& m) {
  const std::string lane = "lane '" + m.lane + "'";
  const std::string limit = "; this engine's limit is " + std::to_string(m.limit);
  if (m.unsupported == "lanes")
    return "the document has " + std::to_string(m.needs) + " lanes" + limit;
  if (m.unsupported == "period")
    return lane + " needs a period of " + std::to_string(m.needs) + " pulses" + limit;
  if (m.unsupported == "accent-levels")
    return lane + " has " + std::to_string(m.needs) + " accent levels" + limit;
  if (m.unsupported == "pulse")
    return lane + " has a pulse of " + m.name + ", which this engine does not support";
  if (m.unsupported == "accent") return lane + " has accents, which this engine does not support";
  return lane + " uses the operator '" + m.name + "', which this engine does not support";
}

namespace {

Error refuse(const std::string& pointer, const std::string& reason) {
  Error e;
  e.kind = Error::Kind::InvalidArgument;
  e.message = (pointer.empty() ? std::string("(root)") : pointer) + ": " + reason;
  return e;
}

}  // namespace

Result<Capabilities> readCapabilities(std::string_view text) {
  using json::Value;
  auto parsed = json::parse(text);
  if (auto* pe = std::get_if<json::ParseError>(&parsed)) {
    return refuse(pe->pointer ? *pe->pointer : "", "not JSON: " + pe->reason);
  }
  const Value& root = std::get<Value>(parsed);
  if (root.type != Value::Type::Object) return refuse("", "a declaration is an object");

  static const char* const kKeys[] = {"capabilitiesVersion", "operators", "accent", "accentLevels",
                                      "maxLanes",             "maxPeriod", "pulses"};
  for (const auto& m : root.members) {
    if (std::find_if(std::begin(kKeys), std::end(kKeys),
                     [&](const char* k) { return m.key == k; }) == std::end(kKeys))
      return refuse("/" + json::pointerToken(m.key), "unknown key '" + m.key + "'");
  }
  auto find = [&](const char* key) -> const Value* {
    for (const auto& m : root.members)
      if (m.key == key) return &m.value;
    return nullptr;
  };

  const Value* version = find("capabilitiesVersion");
  if (!version) return refuse("", "capabilitiesVersion is required");
  if (version->type != Value::Type::Integer || version->integer < 1 ||
      version->integer > 2)
    return refuse("/capabilitiesVersion", "capabilitiesVersion must be the integer 1 or 2");
  if (version->integer == 1 && find("accentLevels"))
    return refuse("/accentLevels", "accentLevels needs capabilitiesVersion 2");

  Capabilities caps;
  const Value* ops = find("operators");
  if (!ops) return refuse("", "operators is required");
  if (ops->type != Value::Type::Array)
    return refuse("/operators", "operators must be an array of operator names");
  for (std::size_t i = 0; i < ops->items.size(); ++i) {
    const Value& v = ops->items[i];
    std::string ptr = "/operators/" + std::to_string(i);
    if (v.type != Value::Type::String) return refuse(ptr, "an operator name is a string");
    if (std::find_if(detail::kOperatorNames.begin(), detail::kOperatorNames.end(),
                     [&](const char* k) { return v.text == k; }) == detail::kOperatorNames.end())
      return refuse(ptr, "'" + v.text + "' is not an operator");
    if (!caps.operators.insert(v.text).second)
      return refuse(ptr, "'" + v.text + "' is listed twice");
  }

  if (const Value* a = find("accent")) {
    if (a->type != Value::Type::Bool) return refuse("/accent", "accent must be a boolean");
    caps.accent = a->boolean;
  }
  if (const Value* v = find("accentLevels")) {
    if (v->type != Value::Type::Integer || v->integer < 1)
      return refuse("/accentLevels", "accentLevels must be a positive integer");
    caps.accentLevels = v->integer;
  }
  if (const Value* v = find("maxLanes")) {
    if (v->type != Value::Type::Integer || v->integer < 1)
      return refuse("/maxLanes", "maxLanes must be a positive integer");
    caps.maxLanes = v->integer;
  }
  if (const Value* v = find("maxPeriod")) {
    if (v->type != Value::Type::Integer || v->integer < 1)
      return refuse("/maxPeriod", "maxPeriod must be a positive integer");
    caps.maxPeriod = v->integer;
  }
  if (const Value* v = find("pulses")) {
    if (v->type != Value::Type::Array)
      return refuse("/pulses", "pulses must be an array of \"p/q\" strings");
    std::vector<Pulse> pulses;
    for (std::size_t i = 0; i < v->items.size(); ++i) {
      const Value& item = v->items[i];
      std::string ptr = "/pulses/" + std::to_string(i);
      if (item.type != Value::Type::String) return refuse(ptr, "a pulse is a string");
      auto pulse = detail::parsePulse(item.text);
      if (!pulse) return refuse(ptr, "'" + item.text + "' is not a pulse \"p/q\"");
      pulses.push_back(*pulse);
    }
    caps.pulses = std::move(pulses);
  }
  return caps;
}

}  // namespace groovespec
