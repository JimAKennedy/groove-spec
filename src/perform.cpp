// SPDX-License-Identifier: Apache-2.0
#include "groovespec/perform.h"

#include <cstddef>
#include <string>
#include <unordered_map>
#include <utility>

#include "check.h"

namespace groovespec {
namespace {

Refusal fromError(const detail::LocatedError& located) {
  const Error& e = located.error;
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
    case Error::Kind::TooMuchWork:
      r.kind = "too-much-work";
      break;
  }
  r.pointer = located.pointer;
  r.line = located.at.line;
  r.column = located.at.column;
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

  // One evaluator for the whole call, so each name is evaluated once.
  Evaluator evaluator(doc.patterns, limits);
  auto evaluated = detail::evaluateDocument(doc, evaluator);
  if (const auto* e = std::get_if<detail::LocatedError>(&evaluated)) {
    return std::vector<Refusal>{fromError(*e)};
  }
  auto& document = std::get<detail::EvaluatedDocument>(evaluated);
  std::vector<Hits>& hits = document.lanes;

  if (capabilities) {
    std::vector<Refusal> refusals;
    for (const Missing& m : detail::missingFrom(doc, *capabilities, hits, evaluator)) {
      Refusal r;
      r.kind = "missing-capability";
      r.statement = m.statement;
      r.lane = m.lane;
      r.unsupported = m.unsupported;
      r.name = m.name;
      r.needs = m.needs;
      r.limit = m.limit;
      r.reason = describe(m);
      refusals.push_back(std::move(r));
    }
    if (!refusals.empty()) return refusals;
  }

  std::unordered_map<std::string, std::size_t> playOf;
  for (std::size_t i = 0; i < doc.plays.size(); ++i) playOf.emplace(doc.plays[i].lane, i);
  Performance performance;
  performance.meter = std::move(document.meter);
  performance.lanes.reserve(doc.lanes.size());
  for (const Lane& lane : doc.lanes) {
    // `read` refuses a lane no `play` names, so there is one.
    performance.lanes.push_back(PerformedLane{lane.name, lane.pulse, lane.stratum,
                                              std::move(hits[playOf.at(lane.name)])});
  }
  return performance;
}

}  // namespace groovespec
