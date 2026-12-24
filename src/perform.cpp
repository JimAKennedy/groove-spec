// SPDX-License-Identifier: Apache-2.0
#include "groovespec/perform.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <unordered_map>
#include <utility>

#include "check.h"
#include "steps.h"
#include "times.h"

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
    case Error::Kind::PassageLength:
      r.kind = "passage-length";
      break;
  }
  r.pointer = located.pointer;
  r.line = located.at.line;
  r.column = located.at.column;
  r.name = e.name;
  r.lane = e.lane;
  r.needs = e.needs;
  r.limit = e.limit;
  r.reason = e.message;
  return r;
}

// The lanes `plays` play, in the order the document declares them.
std::vector<PerformedLane> performedLanes(const Document& doc,
                                          const std::unordered_map<std::string, std::size_t>& laneOf,
                                          const std::vector<Play>& plays,
                                          std::vector<Hits>& hits,
                                          std::vector<std::vector<Break>>& breaks) {
  std::vector<std::pair<std::size_t, std::size_t>> order;  // the lane, then its play
  order.reserve(plays.size());
  for (std::size_t i = 0; i < plays.size(); ++i) order.emplace_back(laneOf.at(plays[i].lane), i);
  std::sort(order.begin(), order.end());
  std::vector<PerformedLane> out;
  out.reserve(order.size());
  for (const auto& [lane, play] : order)
    out.push_back(PerformedLane{doc.lanes[lane].name, doc.lanes[lane].pulse,
                                doc.lanes[lane].stratum, std::move(hits[play]),
                                std::move(breaks[play])});
  return out;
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

  if (capabilities) {
    std::vector<Refusal> refusals;
    for (const Missing& m : detail::missingFrom(doc, *capabilities, document, evaluator)) {
      Refusal r;
      r.kind = "missing-capability";
      r.passage = m.passage;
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

  std::unordered_map<std::string, std::size_t> laneOf;
  for (std::size_t i = 0; i < doc.lanes.size(); ++i) laneOf.emplace(doc.lanes[i].name, i);
  const std::vector<detail::Part> parts = detail::partsOf(doc);
  Performance performance;
  for (std::size_t i = 0; i < parts.size(); ++i) {
    detail::EvaluatedPart& part = document.parts[i];
    auto lanes = performedLanes(doc, laneOf, parts[i].plays, part.lanes, part.breaks);
    if (parts[i].passage) {
      performance.passages.push_back(
          PerformedPassage{parts[i].passage->name, std::move(lanes), std::move(part.meter)});
    } else {
      performance.lanes = std::move(lanes);
      performance.meter = std::move(part.meter);
    }
  }
  performance.arrangement = std::move(document.arrangement);
  return performance;
}

namespace {

bool silenced(const std::vector<Break>& breaks, std::int64_t pulse) {
  for (const Break& b : breaks)
    if (detail::mulModulo(pulse % b.cycle, b.step % b.cycle, b.cycle) >= b.from) return true;
  return false;
}

}  // namespace

bool sounds(const PerformedLane& lane, std::int64_t pulse) {
  const std::vector<std::int64_t>& hits = lane.hits.onsets.pulses;
  return std::binary_search(hits.begin(), hits.end(), pulse % lane.hits.onsets.period) &&
         !silenced(lane.breaks, pulse);
}

Result<std::vector<TimedHit>> hitsOf(const PlacedPassage& entry, const PerformedLane& lane,
                                     Limits limits) {
  Error e;
  const std::vector<std::int64_t>& pulses = lane.hits.onsets.pulses;
  const std::int64_t period = lane.hits.onsets.period;
  const detail::Steps steps(Pulse{entry.length.num, entry.length.den}, lane.pulse);
  if (steps.y != 1) {
    e.message = "the entry's length is not a whole number of the lane's pulses";
    return e;
  }
  std::vector<TimedHit> out;
  if (pulses.empty()) return out;

  // The entry lasts `count` pulses: whole periods, and then part of one.
  const auto count = detail::product(steps.xa, steps.xb);
  const auto size = static_cast<std::int64_t>(pulses.size());
  const std::int64_t rest =
      count ? std::lower_bound(pulses.begin(), pulses.end(), *count % period) - pulses.begin() : 0;
  const auto whole = count ? detail::product(*count / period, size) : std::nullopt;
  const auto total = whole ? detail::sum(*whole, rest) : std::nullopt;
  // A count no vector can hold is refused even without a limit.
  if (!total || *total > limits.maxWork ||
      static_cast<std::uint64_t>(*total) > static_cast<std::uint64_t>(out.max_size())) {
    e.kind = Error::Kind::TooMuchWork;
    e.message = "the entry holds more hits than can be listed; the limit is " +
                std::to_string(limits.maxWork);
    e.limit = limits.maxWork;
    return e;
  }
  if (lane.breaks.empty()) out.reserve(static_cast<std::size_t>(*total));
  for (std::int64_t i = 0; i < *total; ++i) {
    const auto k = static_cast<std::size_t>(i % size);
    const std::int64_t pulse = i / size * period + pulses[k];
    if (silenced(lane.breaks, pulse)) continue;
    const auto offset = detail::repeated(Time{lane.pulse.num, lane.pulse.den}, pulse);
    const auto at = offset ? detail::added(entry.start, *offset) : std::nullopt;
    if (!at) {
      e.kind = Error::Kind::PeriodTooLong;
      e.message = "working out the time of a hit takes more than 64 bits";
      e.limit = limits.maxPeriod;
      return e;
    }
    out.push_back(TimedHit{*at, lane.hits.levels[k]});
  }
  return out;
}

}  // namespace groovespec
