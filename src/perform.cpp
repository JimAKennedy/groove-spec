// SPDX-License-Identifier: Apache-2.0
#include "groovespec/perform.h"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <limits>
#include <map>
#include <string>
#include <unordered_map>
#include <utility>

#include "chance.h"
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
                                          detail::EvaluatedPart& part) {
  std::vector<std::pair<std::size_t, std::size_t>> order;  // the lane, then its play
  order.reserve(plays.size());
  for (std::size_t i = 0; i < plays.size(); ++i) order.emplace_back(laneOf.at(plays[i].lane), i);
  std::sort(order.begin(), order.end());
  std::vector<PerformedLane> out;
  out.reserve(order.size());
  const auto made = [&doc](std::size_t lane, detail::EvaluatedPart& from, std::size_t play) {
    return PerformedLane{doc.lanes[lane].name, doc.lanes[lane].pulse,
                                doc.lanes[lane].stratum, std::move(from.lanes[play]),
                                std::move(from.breaks[play]), std::move(from.changes[play]),
                                std::move(from.shifts[play]),
                                from.chosen[play] ? from.chosen[play]->voices
                                                  : std::vector<std::string>{},
                                from.tuned[play] ? std::optional(from.tuned[play]->tuning->unit)
                                                 : std::nullopt,
                                std::move(from.laws[play]),
                                from.tuned[play] ? from.tuned[play]->tuning->origin : std::nullopt,
                                doc.lanes[lane].lengths, doc.lanes[lane].dynamics};
  };
  for (const auto& [lane, play] : order) {
    out.push_back(made(lane, part, play));
    for (detail::Later& later : part.then[play])
      out.back().then.push_back(ChangedLane{later.at, later.atPulse, made(lane, later.part, 0)});
  }
  return out;
}

}  // namespace

std::variant<Performance, std::vector<Refusal>> perform(
    std::string_view json, const std::optional<Capabilities>& capabilities, Limits limits,
    std::optional<std::int64_t> seed) {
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
  Document& doc = std::get<Document>(read_result);
  if (seed) doc.seed = seed;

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
    auto lanes = performedLanes(doc, laneOf, parts[i].plays, part);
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

// Whether onset `i`, counted in one period, is there at `pulse`.
bool present(const std::vector<Change>& changes, std::size_t i, std::int64_t pulse) {
  if (changes.empty()) return true;
  auto last = std::upper_bound(changes.begin(), changes.end(), pulse,
                               [](std::int64_t p, const Change& c) { return p < c.startPulse; });
  if (last != changes.begin()) --last;
  return (pulse >= last->atPulse[i]) == (last->type == Change::Type::Construction);
}

// Whether `law` concerns the lane's hit at `pulse` of its period.
bool concerns(const PerformedLaw& law, std::int64_t pulse) {
  return !law.in || std::binary_search(law.in->begin(), law.in->end(), pulse);
}

// How far `pulse` is into a period while the lane is at `offset`, in 64 bits wherever they are.
std::int64_t movedBack(std::int64_t pulse, std::int64_t offset, std::int64_t period) {
  const std::int64_t turned = offset % period;  // the sign of `offset`
  const std::int64_t back = pulse % period - (turned < 0 ? turned + period : turned);
  return back < 0 ? back + period : back;
}

// The draw of `law` for the hit that `pulse` plays while the lane is at `offset`: that of the pulse the
// hit was moved from, in its loop or else modulo 2^64.
std::uint64_t drawOf(const PerformedLaw& law, std::int64_t pulse, std::int64_t offset, std::int64_t playing) {
  const std::uint64_t n = law.loop ? static_cast<std::uint64_t>(movedBack(pulse, offset, *law.loop))
                                   : static_cast<std::uint64_t>(pulse) - static_cast<std::uint64_t>(offset);
  return chance::draw(law.key, law.again == Law::Again::Redraw ? static_cast<std::uint64_t>(playing) : 0, n);
}

// Whether `law` keeps the hit that `pulse` plays while the lane is at `offset`.
bool keeps(const PerformedLaw& law, std::int64_t pulse, std::int64_t offset, std::int64_t playing) {
  const std::uint64_t drawn = drawOf(law, pulse, offset, playing);
  if (!law.moving) return chance::choose(drawn, law.keep.den) < law.keep.num;
  // The chance is that of the pulse the hit was moved from. One past 64 bits is past every span.
  constexpr std::int64_t kLast = std::numeric_limits<std::int64_t>::max();
  const std::int64_t from = offset < 0 && pulse > kLast + offset ? kLast : pulse - offset;
  const Moving& m = *law.moving;
  const std::int64_t passed = from <= m.start / m.step                       ? 0
                              : from > (m.start + (m.length - 1)) / m.step ? m.length
                                                                             : from * m.step - m.start;
  return chance::keeps(drawn, law.keep, m.to, passed, m.length);
}

// Whether the laws, and `given` where there is one, keep the hit at `onset` of the period, which `pulse` plays while
// the lane is at `offset`.
bool kept(const std::vector<PerformedLaw>& laws, const PerformedLaw* given, std::int64_t onset, std::int64_t pulse, std::int64_t offset,
          std::int64_t playing) {
  for (const PerformedLaw& law : laws)
    if (law.kind == Law::Kind::Keep && concerns(law, onset) && !keeps(law, pulse, offset, playing)) return false;
  return !given || keeps(*given, pulse, offset, playing);
}

// Hit `i` of the period, as `pulse` plays it while `lane` is at `offset`: what was chosen for it, and what the laws draw.
Sounding soundingOf(const PerformedLane& lane, std::size_t i, std::int64_t pulse, std::int64_t offset, std::int64_t playing) {
  const Hits& hits = lane.hits;
  const auto of = [&](const auto& values) { return values.empty() ? 0 : values[i]; };
  Sounding hit{hits.levels[i], of(hits.voices), hits.steps.empty() ? 0 : hits.steps[i]};
  auto length = static_cast<std::size_t>(of(hits.lengths)), dynamic = static_cast<std::size_t>(of(hits.dynamics));
  for (const PerformedLaw& law : lane.laws) {
    if (law.kind == Law::Kind::Keep) continue;
    const std::int64_t choice = chance::choose(drawOf(law, pulse, offset, playing), law.upTo.back());
    const auto first = std::upper_bound(law.upTo.begin(), law.upTo.end(), choice);
    const std::int64_t taken = law.weights[static_cast<std::size_t>(first - law.upTo.begin())].of;
    if (law.kind == Law::Kind::Voice) hit.voice = static_cast<std::int32_t>(taken);
    if (law.kind == Law::Kind::Pitch) hit.step = taken;
    if (law.kind == Law::Kind::Length) length = static_cast<std::size_t>(taken);
    if (law.kind == Law::Kind::Dynamic) dynamic = static_cast<std::size_t>(taken);
  }
  if (!lane.lengths.empty()) hit.length = lane.lengths[length];
  if (!lane.dynamics.empty()) hit.dynamic = lane.dynamics[dynamic];
  return hit;
}

// Which of `lane.then` is in force at `pulse`, counted from 1, and 0 for the lane as it starts.
std::size_t inForce(const PerformedLane& lane, std::int64_t pulse) {
  const auto next = std::upper_bound(lane.then.begin(), lane.then.end(), pulse,
                                     [](std::int64_t p, const ChangedLane& c) { return p < c.atPulse; });
  return static_cast<std::size_t>(next - lane.then.begin());
}

// The pulses of a lane from `from` up to and not including `to` between two shifts or changes, where
// it is as `lane` says, pulse `from` plays pulse `first` of the period and the lane is at `offset`.
struct Stretch {
  const PerformedLane* lane;
  std::int64_t from, to, first, offset;
};

// How many hits a stretch has, in time that grows only with the logarithm of theirs.
std::int64_t hitsIn(const Stretch& stretch, const Onsets& onsets) {
  const auto before = [&](std::int64_t pulse) {
    return static_cast<std::int64_t>(
        std::lower_bound(onsets.pulses.begin(), onsets.pulses.end(), pulse) - onsets.pulses.begin());
  };
  const std::int64_t length = stretch.to - stretch.from, rest = length % onsets.period;
  // Whole periods, and then `rest` pulses that start at `first` and may pass the period's end.
  const std::int64_t whole = length / onsets.period * static_cast<std::int64_t>(onsets.pulses.size());
  const std::int64_t left = onsets.period - stretch.first;
  return whole + (rest <= left ? before(stretch.first + rest) - before(stretch.first)
                               : before(onsets.period) - before(stretch.first) + before(rest - left));
}

}  // namespace

std::int64_t detail::shortestPeriod(const Hits& hits, const std::vector<Change>& changes,
                                    const std::vector<PerformedLaw>& laws) {
  const bool someConcerned = std::any_of(laws.begin(), laws.end(), [](const PerformedLaw& law) { return law.in.has_value(); });
  if (changes.empty() && !someConcerned) return reduce(hits).onsets.period;
  // Give each hit a number for all it takes and its times, and the laws that concern it,
  // together, and let those repeat.
  std::map<std::vector<std::int64_t>, std::int32_t> numbers;
  Hits numbered = hits;
  numbered.voices.clear();
  numbered.steps.clear();
  numbered.lengths.clear();
  numbered.dynamics.clear();
  for (std::size_t i = 0; i < hits.levels.size(); ++i) {
    const auto of = [&](const auto& values) { return values.empty() ? std::int64_t{0} : std::int64_t{values[i]}; };
    std::vector<std::int64_t> what{of(hits.levels), of(hits.voices), of(hits.steps), of(hits.lengths), of(hits.dynamics)};
    for (const Change& change : changes) {
      what.push_back(change.at[i].num);
      what.push_back(change.at[i].den);
    }
    for (const PerformedLaw& law : laws) what.push_back(concerns(law, hits.onsets.pulses[i]) ? 1 : 0);
    numbered.levels[i] =
        numbers.emplace(std::move(what), static_cast<std::int32_t>(numbers.size())).first->second;
  }
  return reduce(numbered).onsets.period;
}

PerformedLane reduce(const PerformedLane& lane) {
  PerformedLane out = lane;
  Onsets& onsets = out.hits.onsets;
  onsets.period = detail::shortestPeriod(lane.hits, lane.changes, lane.laws);
  const auto left = static_cast<std::size_t>(
      std::lower_bound(onsets.pulses.begin(), onsets.pulses.end(), onsets.period) -
      onsets.pulses.begin());
  onsets.pulses.resize(left);
  out.hits.levels.resize(left);
  if (!out.hits.voices.empty()) out.hits.voices.resize(left);
  if (!out.hits.steps.empty()) out.hits.steps.resize(left);
  if (!out.hits.lengths.empty()) out.hits.lengths.resize(left);
  if (!out.hits.dynamics.empty()) out.hits.dynamics.resize(left);
  for (Change& change : out.changes) {
    change.at.resize(left);
    change.atPulse.resize(left);
  }
  for (PerformedLaw& law : out.laws)
    if (law.in) law.in->erase(std::lower_bound(law.in->begin(), law.in->end(), onsets.period), law.in->end());
  for (ChangedLane& each : out.then) each.lane = reduce(each.lane);
  return out;
}

std::optional<Sounding> hitAt(const PerformedLane& starts, std::int64_t pulse, std::int64_t playing, const PerformedLaw* law) {
  const std::size_t now = inForce(starts, pulse);
  const PerformedLane& lane = now == 0 ? starts : starts.then[now - 1].lane;
  const std::vector<std::int64_t>& hits = lane.hits.onsets.pulses;
  const auto next =
      std::upper_bound(lane.shifts.begin(), lane.shifts.end(), pulse,
                       [](std::int64_t p, const Shift& s) { return p < s.atPulse; });
  const std::int64_t offset = next == lane.shifts.begin() ? 0 : std::prev(next)->offset;
  const std::int64_t p = movedBack(pulse, offset, lane.hits.onsets.period);
  const auto hit = std::lower_bound(hits.begin(), hits.end(), p);
  if (hit == hits.end() || *hit != p) return std::nullopt;
  const auto i = static_cast<std::size_t>(hit - hits.begin());
  if (!present(lane.changes, i, pulse) || silenced(lane.breaks, pulse) || !kept(lane.laws, law, p, pulse, offset, playing))
    return std::nullopt;
  return soundingOf(lane, i, pulse, offset, playing);
}

std::string keyText(std::uint64_t key) {
  std::string out(16, '0');
  for (std::size_t i = 16; i-- > 0; key >>= 4) out[i] = "0123456789abcdef"[key & 15];
  return out;
}

std::optional<std::int32_t> heard(const PerformedLane& lane, std::int64_t pulse, std::int64_t playing, const PerformedLaw* law) {
  const auto hit = hitAt(lane, pulse, playing, law);
  return hit ? std::optional(hit->level) : std::nullopt;
}

bool sounds(const PerformedLane& lane, std::int64_t pulse, std::int64_t playing, const PerformedLaw* law) {
  return heard(lane, pulse, playing, law).has_value();
}

const PerformedLaw* lawOf(const PlacedPassage& entry, std::string_view lane) {
  for (const GivenLaw& each : entry.laws)
    if (each.lane == lane) return &each.law;
  return nullptr;
}

Result<std::vector<TimedHit>> hitsOf(const PlacedPassage& entry, const PerformedLane& starts,
                                     Limits limits) {
  Error e;
  const detail::Steps steps(Pulse{entry.length.num, entry.length.den}, starts.pulse);
  if (steps.y != 1) {
    e.message = "the entry's length is not a whole number of the lane's pulses";
    return e;
  }
  const PerformedLaw* given = lawOf(entry, starts.name);
  std::vector<TimedHit> out;
  const auto silent = [](const PerformedLane& lane) { return lane.hits.onsets.pulses.empty(); };
  if (silent(starts) && std::all_of(starts.then.begin(), starts.then.end(), [&](const ChangedLane& each) { return silent(each.lane); }))
    return out;

  // The entry lasts `count` pulses, parted where the lane or its offset changes. The hits are no
  // more than the pulses, so adding them up stays within 64 bits.
  const auto count = detail::product(steps.xa, steps.xb);
  std::vector<Stretch> stretches;
  std::optional<std::int64_t> total;
  if (count) {
    total = 0;
    std::int64_t offset = 0, from = 0;
    std::size_t shift = 0, change = 0;  // the next of each
    const PerformedLane* lane = &starts;
    while (from < *count) {
      for (; shift < starts.shifts.size() && starts.shifts[shift].atPulse <= from; ++shift) offset = starts.shifts[shift].offset;
      for (; change < starts.then.size() && starts.then[change].atPulse <= from; ++change) lane = &starts.then[change].lane;
      std::int64_t to = *count;
      if (shift < starts.shifts.size()) to = std::min(to, starts.shifts[shift].atPulse);
      if (change < starts.then.size()) to = std::min(to, starts.then[change].atPulse);
      stretches.push_back(Stretch{lane, from, to, movedBack(from, offset, lane->hits.onsets.period), offset});
      *total += hitsIn(stretches.back(), lane->hits.onsets);
      from = to;
    }
  }
  // A count no vector can hold is refused even without a limit.
  if (!total || *total > limits.maxWork ||
      static_cast<std::uint64_t>(*total) > static_cast<std::uint64_t>(out.max_size())) {
    e.kind = Error::Kind::TooMuchWork;
    e.message = "the entry holds more hits than can be listed; the limit is " +
                std::to_string(limits.maxWork);
    e.limit = limits.maxWork;
    return e;
  }
  if (starts.breaks.empty() && starts.changes.empty() && starts.laws.empty() && !given) out.reserve(static_cast<std::size_t>(*total));
  for (const Stretch& stretch : stretches) {
    const PerformedLane& lane = *stretch.lane;
    const std::vector<std::int64_t>& pulses = lane.hits.onsets.pulses;
    const std::int64_t period = lane.hits.onsets.period;
    if (pulses.empty()) continue;
    const std::int64_t length = stretch.to - stretch.from;
    auto k = static_cast<std::size_t>(
        std::lower_bound(pulses.begin(), pulses.end(), stretch.first) - pulses.begin());
    // Where the period being played starts, counted from the stretch's start.
    std::int64_t start = -stretch.first;
    for (;; ++k) {
      if (k == pulses.size()) {
        if (start >= length - period) break;
        start += period;
        k = 0;
      }
      if (start >= length - pulses[k]) break;
      const std::int64_t pulse = stretch.from + (start + pulses[k]);
      if (!present(lane.changes, k, pulse) || silenced(lane.breaks, pulse) ||
          !kept(lane.laws, given, pulses[k], pulse, stretch.offset, entry.playing))
        continue;
      const auto offset = detail::repeated(Time{lane.pulse.num, lane.pulse.den}, pulse);
      const auto at = offset ? detail::added(entry.start, *offset) : std::nullopt;
      if (!at) {
        e.kind = Error::Kind::PeriodTooLong;
        e.message = "working out the time of a hit takes more than 64 bits";
        e.limit = limits.maxPeriod;
        return e;
      }
      const Sounding hit = soundingOf(lane, k, pulse, stretch.offset, entry.playing);
      out.push_back(TimedHit{*at, hit.level, hit.voice, hit.step, hit.length, hit.dynamic});
    }
  }
  return out;
}

}  // namespace groovespec
