// SPDX-License-Identifier: Apache-2.0
#include "groovespec/capabilities.h"

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "expression.h"
#include "json.h"

namespace groovespec {
namespace {

// The least common multiple, or 0 when it does not fit in 64 bits.
std::int64_t lcmOrZero(std::int64_t a, std::int64_t b) {
  std::int64_t g = std::gcd(a, b);
  std::int64_t q = a / g;
  if (q > INT64_MAX / b) return 0;
  return q * b;
}

// The operators of `root` that `caps` lacks, once each, in the order first met
// depth-first and left to right, following references. Iterative, so a long
// chain of names does not deepen the stack.
void walkOperators(const Pattern& root, const PatternTable& table, const Capabilities& caps,
                   std::set<std::string>& reported, std::set<std::string>& entered,
                   std::vector<std::string>& out) {
  std::vector<const Pattern*> stack{&root};
  while (!stack.empty()) {
    const Pattern* p = stack.back();
    stack.pop_back();
    std::string name = detail::kOperatorNames[static_cast<std::size_t>(p->op())];
    if (!caps.operators.count(name) && reported.insert(name).second) out.push_back(name);
    if (p->op() == Pattern::Op::Ref) {
      auto it = table.find(p->name());
      if (it != table.end() && entered.insert(p->name()).second) stack.push_back(&it->second);
    } else {
      const auto& ops = p->operands();
      for (auto i = ops.rbegin(); i != ops.rend(); ++i) stack.push_back(&*i);
    }
  }
}

}  // namespace

Result<std::vector<Missing>> check(const Document& doc, const Capabilities& caps, Limits limits) {
  for (const Play& p : doc.plays) {
    auto r = evaluateLane(p.pattern, p.accent, doc.patterns, limits);
    if (auto* e = std::get_if<Error>(&r)) return *e;
  }
  for (const std::string& name : doc.patternOrder) {
    auto r = evaluate(Pattern::ref(name), doc.patterns, limits);
    if (auto* e = std::get_if<Error>(&r)) return *e;
  }

  std::vector<Missing> missing;
  if (caps.maxLanes && doc.lanes.size() > *caps.maxLanes) {
    missing.push_back(Missing{std::nullopt, "", "lanes", "",
                              static_cast<std::int64_t>(doc.lanes.size()),
                              static_cast<std::int64_t>(*caps.maxLanes)});
  }

  for (const Play& p : doc.plays) {
    std::set<std::string> reported, entered;
    std::vector<std::string> names;
    walkOperators(p.pattern, doc.patterns, caps, reported, entered, names);
    if (p.accent) walkOperators(*p.accent, doc.patterns, caps, reported, entered, names);
    for (auto& n : names) missing.push_back(Missing{p.statement, p.lane, "operator", n, 0, 0});

    if (p.accent && !caps.accent)
      missing.push_back(Missing{p.statement, p.lane, "accent", "", 0, 0});

    if (caps.pulses) {
      auto lane = std::find_if(doc.lanes.begin(), doc.lanes.end(),
                               [&](const Lane& l) { return l.name == p.lane; });
      if (lane != doc.lanes.end() &&
          std::find(caps.pulses->begin(), caps.pulses->end(), lane->pulse) == caps.pulses->end()) {
        missing.push_back(Missing{p.statement, p.lane, "pulse",
                                  std::to_string(lane->pulse.num) + "/" +
                                      std::to_string(lane->pulse.den),
                                  0, 0});
      }
    }

    if (caps.maxPeriod) {
      std::int64_t period = 1;
      bool fits = true;
      auto fold = [&](const Pattern& pat) {
        auto r = evaluate(pat, doc.patterns, limits);
        const auto* on = std::get_if<Onsets>(&r);
        if (!on || !fits) return;
        std::int64_t l = lcmOrZero(period, reduce(*on).period);
        if (l == 0) {
          fits = false;
        } else {
          period = l;
        }
      };
      fold(p.pattern);
      if (p.accent) fold(*p.accent);
      if (!fits) {
        missing.push_back(Missing{p.statement, p.lane, "period", "", 0, *caps.maxPeriod});
      } else if (period > *caps.maxPeriod) {
        missing.push_back(Missing{p.statement, p.lane, "period", "", period, *caps.maxPeriod});
      }
    }
  }
  return missing;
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

  static const char* const kKeys[] = {"capabilitiesVersion", "operators", "accent",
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
  if (version->type != Value::Type::Integer || version->integer != 1)
    return refuse("/capabilitiesVersion", "capabilitiesVersion must be the integer 1");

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
  if (const Value* v = find("maxLanes")) {
    if (v->type != Value::Type::Integer || v->integer < 1)
      return refuse("/maxLanes", "maxLanes must be a positive integer");
    caps.maxLanes = static_cast<std::size_t>(v->integer);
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
