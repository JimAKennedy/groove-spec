// SPDX-License-Identifier: Apache-2.0
#include "groovespec/perform.h"

#include <string>
#include <utility>

#include "json.h"

namespace groovespec {
namespace {

Refusal fromError(const Error& e, std::optional<std::string> pointer) {
  Refusal r;
  switch (e.kind) {
    case Error::Kind::InvalidArgument:
      r.kind = "invalid-argument";
      break;
    case Error::Kind::UnknownName:
      r.kind = "unknown-name";
      break;
    case Error::Kind::CircularName:
      r.kind = "circular-name";
      break;
    case Error::Kind::PeriodTooLong:
      r.kind = "period-too-long";
      break;
  }
  r.pointer = std::move(pointer);
  r.name = e.name;
  r.needs = e.needs;
  r.limit = e.limit;
  r.reason = e.message;
  return r;
}

}  // namespace

std::variant<Performance, std::vector<Refusal>> perform(
    std::string_view json, const std::optional<Capabilities>& capabilities, Limits limits) {
  auto read_result = read(json);
  if (const auto* problems = std::get_if<std::vector<Problem>>(&read_result)) {
    std::vector<Refusal> refusals;
    for (const Problem& p : *problems) {
      Refusal r;
      r.kind = p.kind == Problem::Kind::Malformed ? "malformed" : "unsupported";
      r.pointer = p.pointer;
      r.line = p.line;
      r.column = p.column;
      r.construct = p.construct;
      r.reason = p.reason;
      refusals.push_back(std::move(r));
    }
    return refusals;
  }
  const Document& doc = std::get<Document>(read_result);

  // Evaluation: the first error met ends perform with one refusal. The hit and
  // accent patterns are evaluated separately so that each refusal is located;
  // evaluateLane is called only once both are known valid, so its one remaining
  // error is the lane's period.
  Performance performance;
  for (const Play& play : doc.plays) {
    const std::string base = "/statements/" + std::to_string(play.statement) + "/play";
    auto hits = evaluate(play.pattern, doc.patterns, limits);
    if (const auto* e = std::get_if<Error>(&hits)) {
      return std::vector<Refusal>{fromError(*e, base + "/pattern")};
    }
    if (play.accent) {
      auto accent = evaluate(*play.accent, doc.patterns, limits);
      if (const auto* e = std::get_if<Error>(&accent)) {
        return std::vector<Refusal>{fromError(*e, base + "/accent")};
      }
    }
    auto lane = evaluateLane(play.pattern, play.accent, doc.patterns, limits);
    if (const auto* e = std::get_if<Error>(&lane)) {
      return std::vector<Refusal>{fromError(*e, base)};
    }
    performance.lanes[play.lane] = std::move(std::get<Hits>(lane));
  }
  // A name a statement reaches has already evaluated without error above, so the
  // first error here is met evaluating a name no statement reaches.
  for (const std::string& name : doc.patternOrder) {
    auto r = evaluate(doc.patterns.at(name), doc.patterns, limits);
    if (const auto* e = std::get_if<Error>(&r)) {
      return std::vector<Refusal>{fromError(*e, "/patterns/" + json::pointerToken(name))};
    }
  }

  if (capabilities) {
    auto checked = check(doc, *capabilities, limits);
    // check follows the same order as the stages above, under the same limits, so
    // everything it evaluates has already evaluated without error: no test
    // reaches this branch. It exists because check's type returns an Error, and
    // perform must neither throw nor drop it.
    if (const auto* e = std::get_if<Error>(&checked)) {
      return std::vector<Refusal>{fromError(*e, std::nullopt)};
    }
    const auto& missing = std::get<std::vector<Missing>>(checked);
    if (!missing.empty()) {
      std::vector<Refusal> refusals;
      for (const Missing& m : missing) {
        Refusal r;
        r.kind = "missing-capability";
        r.statement = m.statement;
        r.lane = m.lane;
        r.unsupported = m.unsupported;
        r.name = m.name;
        r.needs = m.needs;
        r.limit = m.limit;
        r.reason = "the engine does not support " + m.unsupported +
                   (m.name.empty() ? std::string() : " '" + m.name + "'");
        refusals.push_back(std::move(r));
      }
      return refusals;
    }
  }
  return performance;
}

}  // namespace groovespec
