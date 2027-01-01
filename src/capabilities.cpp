// SPDX-License-Identifier: Apache-2.0
#include "groovespec/capabilities.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <iterator>
#include <limits>
#include <map>
#include <numeric>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

#include "chance.h"
#include "check.h"
#include "steps.h"
#include "times.h"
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

// Whether `then` could have been read, where `metered` says whether a meter is in force.
bool isInOrder(const std::vector<Then>& then, bool metered) {
  std::int64_t before = 0;
  for (const Then& each : then) {
    if (!metered || each.bar <= before) return false;
    before = each.bar;
  }
  return true;
}

// The pattern of a play as written: its period, and the hits in one.
struct Written {
  std::int64_t period;
  std::size_t hits;
};

std::optional<detail::LocatedError> evaluatePlays(const std::vector<Play>& plays,
                                                  const std::string& pointer,
                                                  const LanePulses& pulses,
                                                  const MeterInForce& meter, Evaluator& evaluator,
                                                  std::vector<Hits>& out,
                                                  std::vector<Written>& written) {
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
    if (!isInOrder(play.then, meter.written != nullptr)) {
      Error e;
      e.message = "a change needs a meter, and a bar after the change before it";
      return detail::LocatedError{std::move(e), base, play.at};
    }
    for (std::size_t i = 0; i < play.then.size(); ++i) {
      auto later = evaluator.evaluate(play.then[i].pattern);
      if (auto* e = std::get_if<Error>(&later))
        return detail::LocatedError{std::move(*e), base + "/then/" + std::to_string(i) + "/pattern", play.then[i].at};
    }
    auto lane = evaluator.lane(std::get<Onsets>(hits), accents);
    if (auto* e = std::get_if<Error>(&lane))
      return detail::LocatedError{std::move(*e), base, play.at};
    out.push_back(std::get<Hits>(std::move(lane)));
    written.push_back(Written{std::get<Onsets>(hits).period, std::get<Onsets>(hits).pulses.size()});
  }
  return std::nullopt;
}

LanePulses pulsesOf(const Document& doc) {
  LanePulses pulses;
  for (const Lane& lane : doc.lanes) pulses.emplace(lane.name, lane.pulse);
  return pulses;
}

Error entryError(Error::Kind kind, std::string message) {
  Error e;
  e.kind = kind;
  e.message = std::move(message);
  return e;
}

using LanesByName = std::unordered_map<std::string, const Lane*>;

LanesByName lanesOf(const Document& doc) {
  LanesByName lanes;
  for (const Lane& lane : doc.lanes) lanes.emplace(lane.name, &lane);
  return lanes;
}

// Whether a sieve of `lane` can be counted from `note`, where there is one.
bool canCount(const Lane& lane, std::optional<std::int32_t> note) { return !note || (lane.tuning && detail::unitsAbove(*lane.tuning, *note)); }
bool canCount(const Lane& lane, const std::vector<Then>& then) {
  return std::all_of(then.begin(), then.end(), [&](const Then& each) { return canCount(lane, each.origin); });
}

// By how much a step of `lane` is below its number in a sieve counted from `own`, or from `held` where there is none
// of its own, or from the lane's own origin. Each can be counted from.
std::int64_t beyond(const Lane& lane, std::optional<std::int32_t> own, std::optional<std::int32_t> held) {
  const std::optional<std::int32_t> note = own ? own : held;
  return note ? *detail::unitsAbove(*lane.tuning, *note) : 0;
}

// Whether everything `choice` gives is one of `lane`'s, and it gives them in one way. `read`
// sees to it; a Document built in code may hold anything.
bool isWhole(const Choice& choice, const Lane& lane) {
  const bool steps = choice.of == Choice::Of::Step;
  if (steps ? !lane.tuning : choice.from.has_value() || choice.origin || !choice.then.empty()) return false;
  if (!canCount(lane, choice.origin) || !canCount(lane, choice.then)) return false;
  const std::size_t listed = detail::listed(lane, choice.of);
  const auto known = [&](std::int64_t voice) {
    if (choice.from) return true;  // whether its scale has them is found when that is evaluated
    if (steps) return voice >= lane.tuning->low && voice <= lane.tuning->high;
    return voice >= 0 && voice < static_cast<std::int64_t>(listed) &&
           voice <= std::numeric_limits<std::int32_t>::max();
  };
  return choice.cycle.empty() != choice.where.empty() && known(choice.otherwise) &&
         std::all_of(choice.cycle.begin(), choice.cycle.end(), known) &&
         std::all_of(choice.where.begin(), choice.where.end(),
                     [&](const Choice::Place& place) { return known(place.use); });
}

bool isChance(const Chance& chance) {
  return chance.num >= 0 && chance.den >= 1 && chance.num <= chance.den && chance.den <= chance::kGreatest;
}

// Whether `law` could have been read, as `isWhole` for a choice.
bool isWhole(const Law& law, const Lane& lane) {
  if (law.loop && *law.loop < 1) return false;
  if (law.kind != Law::Kind::Pitch && (law.from || law.any || law.origin || !law.then.empty() || !law.where.empty())) return false;
  if (law.kind == Law::Kind::Keep)
    return isChance(law.keep) && law.to.has_value() == law.span.has_value() &&
           (!law.to || (isChance(*law.to) && law.span->from >= 0 && law.span->from < law.span->to));
  if (law.to || law.span) return false;
  const bool steps = law.kind == Law::Kind::Pitch;
  if (law.in || (steps && !lane.tuning)) return false;
  if (!canCount(lane, law.origin) || !canCount(lane, law.then)) return false;
  const std::size_t listed = detail::listed(lane, detail::drawnBy(law.kind));
  if (!law.where.empty()) {
    const auto isWeight = [](std::int64_t weight) { return weight >= 0 && weight <= chance::kGreatest; };
    return law.weights.empty() && !law.any && isWeight(law.otherwise) &&
           std::all_of(law.where.begin(), law.where.end(), [&](const WeightPlace& place) { return isWeight(place.weight) && canCount(lane, place.origin); });
  }
  if (law.any) return law.weights.empty();
  if (law.from) {  // in any order, each once
    std::vector<std::int64_t> members;
    for (const Weight& each : law.weights) members.push_back(each.of);
    std::sort(members.begin(), members.end());
    if (std::adjacent_find(members.begin(), members.end()) != members.end()) return false;
  }
  std::int64_t sum = 0;
  for (std::size_t i = 0; i < law.weights.size(); ++i) {
    const auto& [of, weight] = law.weights[i];
    if (!law.from && (steps ? of < lane.tuning->low || of > lane.tuning->high
              : of < 0 || of >= static_cast<std::int64_t>(listed) || of > std::numeric_limits<std::int32_t>::max()))
      return false;
    if (weight < 0 || weight > chance::kGreatest - sum || (!law.from && i != 0 && of <= law.weights[i - 1].of)) return false;
    sum += weight;
  }
  return sum > 0;
}

// The furthest step of `unit` that is no further from step 0 than a note `semitones` above it: the
// highest such step, or with `down` the lowest. Exact, or the greatest there is where 64 bits
// do not hold it.
std::int64_t furthestStep(std::int32_t semitones, Pulse unit, bool down) {
  const std::int64_t n = semitones < 0 ? -semitones : semitones;
  // n semitones are n * den / num twelfths of a step. The part of den / num below 1 is `left` / num, and
  // n of that are `whole` and rest / num; the part above it is taken apart by 12, so that no product
  // is much greater than the steps themselves.
  const std::int64_t each = unit.den / unit.num, left = unit.den % unit.num;
  std::int64_t whole = 0, rest = 0;
  for (std::int64_t i = 0; i < n; ++i) {
    rest -= unit.num - left;
    if (rest < 0) rest += unit.num;
    else ++whole;
  }
  const std::int64_t twelfths = n * (each % 12) + whole;
  const auto most = detail::product(n, each / 12);
  const auto steps = most ? detail::sum(*most, twelfths / 12) : std::nullopt;
  const bool more = twelfths % 12 != 0 || rest != 0;
  if (!steps || (*steps == std::numeric_limits<std::int64_t>::max() && more))
    return semitones < 0 ? std::numeric_limits<std::int64_t>::min() : std::numeric_limits<std::int64_t>::max();
  const std::int64_t near = *steps;
  const std::int64_t beyond = near + (more ? 1 : 0);
  return semitones < 0 ? -(down ? near : beyond) : down ? beyond : near;
}

// `bars` bars of `meter`, in whole notes.
std::optional<Time> inWholeNotes(const EvaluatedMeter& meter, std::int64_t bars) {
  const auto bar = detail::repeated(Time{meter.pulse.num, meter.pulse.den}, meter.bar);
  return bar ? detail::repeated(*bar, bars) : std::nullopt;
}

// Where bars fall in a lane, in whole notes and in its pulses, up to bar `last`.
struct BarLines {
  Time bar;
  std::int64_t a = 1, y = 1;  // one bar is a/y pulses

  // Empty when 64 bits do not hold every one of them.
  static std::optional<BarLines> upTo(std::int64_t last, const EvaluatedMeter& meter, Pulse lane) {
    const auto bar = inWholeNotes(meter, 1);
    if (!bar) return std::nullopt;
    const detail::Steps steps(Pulse{bar->num, bar->den}, lane);
    const auto a = detail::product(steps.xa, steps.xb);
    if (!a || !steps.y || !detail::product(*a, last) || !detail::repeated(*bar, last))
      return std::nullopt;
    return BarLines{*bar, *a, *steps.y};
  }
  Time time(std::int64_t bars) const { return *detail::repeated(bar, bars); }
  // The first pulse at or after it.
  std::int64_t pulse(std::int64_t bars) const {
    const std::int64_t scaled = a * bars;
    return scaled / y + (scaled % y != 0 ? 1 : 0);
  }
};

// Which pulses of one period of `onsets` it holds.
std::vector<bool> pulsesOf(const Onsets& onsets) {
  std::vector<bool> holds(static_cast<std::size_t>(onsets.period));
  for (const std::int64_t p : onsets.pulses) holds[static_cast<std::size_t>(p)] = true;
  return holds;
}

// The steps of a lane that a statement or a law chooses among by number (design §3.9), from the
// lowest up, and how many of them are below step 0.
struct Scale {
  std::vector<std::int64_t> steps;
  std::int64_t below = 0;

  // Empty when it has no such member.
  std::optional<std::int64_t> member(std::int64_t number) const {
    if (number < -below || number >= static_cast<std::int64_t>(steps.size()) - below) return std::nullopt;
    return steps[static_cast<std::size_t>(number + below)];
  }
};

// The members of `from`, each step `beyond` below its number there, or without one every step of the lane.
Result<Scale> scaleOf(const std::optional<Pattern>& from, const Lane& lane, std::int64_t beyond, Evaluator& evaluator) {
  auto steps = evaluator.within(from ? *from : Pattern::residue(1, {0}), lane.tuning->low, lane.tuning->high, beyond);
  if (auto* e = std::get_if<Error>(&steps)) return std::move(*e);
  Scale scale;
  scale.steps = std::get<std::vector<std::int64_t>>(std::move(steps));
  if (scale.steps.empty())
    return entryError(Error::Kind::InvalidArgument,
                      "this scale has no step from " + std::to_string(lane.tuning->low) + " to " + std::to_string(lane.tuning->high) +
                          ", the range of lane '" + lane.name + "'");
  scale.below = std::lower_bound(scale.steps.begin(), scale.steps.end(), 0) - scale.steps.begin();
  return scale;
}

Error notInScale(const Scale& scale, std::int64_t number) {
  return entryError(Error::Kind::InvalidArgument,
                    "the scale has no member " + std::to_string(number) + " in the lane's range: they go from " + std::to_string(-scale.below) +
                        " to " + std::to_string(static_cast<std::int64_t>(scale.steps.size()) - scale.below - 1));
}

// Gives each hit of the part's lanes the voice and the step that the part's choices give it
// (design §3.8, §3.9), and each lane its laws (§3.10), in statement order and
// each lane over a period in which they too repeat.
std::optional<detail::LocatedError> evaluateChoices(const detail::Part& part,
                                                    const std::optional<std::int64_t>& seed,
                                                    const std::string& pointer,
                                                    const LanesByName& lanes,
                                                    const MeterInForce& meter,
                                                    const std::vector<Written>& written,
                                                    Evaluator& evaluator,
                                                    detail::EvaluatedPart& out) {
  out.chosen.resize(part.plays.size());
  out.tuned.resize(part.plays.size());
  out.laws.resize(part.plays.size());
  struct Given {
    bool length = false, dynamic = false;  // whether a statement or a law gives them
  };
  std::vector<Given> fixed(part.plays.size());
  // Each hit of a lane that has an origin is a note, at step 0 where nothing chooses, and each of one that
  // lists lengths or dynamics has one, the first where nothing does.
  const auto giveNotes = [&]() -> std::optional<detail::LocatedError> {
    for (std::size_t i = 0; i < part.plays.size(); ++i) {
      const auto found = lanes.find(part.plays[i].lane);
      if (found == lanes.end()) continue;
      const Lane& lane = *found->second;
      Hits& hits = out.lanes[i];
      if (lane.tuning && lane.tuning->origin) {
        if (!out.tuned[i]) hits.steps.assign(hits.onsets.pulses.size(), 0);
        out.tuned[i] = &lane;
      }
      if (lane.lengths.empty() && lane.dynamics.empty()) continue;
      // A performance holds the lists once for each passage that plays the lane.
      if (auto e = evaluator.countWork(static_cast<std::int64_t>(lane.lengths.size() + lane.dynamics.size())))
        return detail::LocatedError{*std::move(e), pointer + "/statements/" + std::to_string(part.plays[i].statement) + "/play", part.plays[i].at};
      if (!lane.lengths.empty() && !fixed[i].length) hits.lengths.assign(hits.onsets.pulses.size(), 0);
      if (!lane.dynamics.empty() && !fixed[i].dynamic) hits.dynamics.assign(hits.onsets.pulses.size(), 0);
    }
    return std::nullopt;
  };
  if (part.choices.empty() && part.laws.empty()) return giveNotes();
  std::unordered_map<std::string, std::size_t> playOf;
  for (std::size_t i = 0; i < part.plays.size(); ++i) playOf.emplace(part.plays[i].lane, i);
  // A performance holds a lane's names once for each passage that chooses among them.
  const auto countNames = [&](const Lane& lane) {
    std::int64_t names = 0;
    for (const std::string& name : lane.voices) names += static_cast<std::int64_t>(name.size());
    return evaluator.countWork(names);
  };
  // Judges each scale a statement at `at` changes to, and then the numbers that count in it: `count` says
  // of them what is wrong, if anything is.
  const auto laterScales = [&](const std::vector<Then>& then, std::optional<std::int32_t> held, const Lane& lane, const std::string& at,
                               const auto& count) -> std::optional<detail::LocatedError> {
    for (std::size_t k = 0; k < then.size(); ++k) {
      const auto found = scaleOf(then[k].pattern, lane, beyond(lane, then[k].origin, held), evaluator);
      if (const auto* e = std::get_if<Error>(&found))
        return detail::LocatedError{*e, at + "/then/" + std::to_string(k) + "/from", then[k].at};
      if (auto e = count(std::get<Scale>(found))) return e;
    }
    return std::nullopt;
  };
  const auto choose = [&](const Choice& given) -> std::optional<detail::LocatedError> {
    Choice choice = given;  // whose numbers become steps where they count the members of a scale
    const std::string at = pointer + "/statements/" + std::to_string(choice.statement) +
                           "/" + detail::kChoiceNames[static_cast<std::size_t>(choice.of)];
    const auto refuse = [&](Error e) { return detail::LocatedError{std::move(e), at, choice.at}; };
    const auto lane = lanes.find(choice.lane);
    if (lane == lanes.end() || !isWhole(choice, *lane->second) || !isInOrder(choice.then, meter.written != nullptr))
      return refuse(entryError(Error::Kind::InvalidArgument,
                               "a choice needs a lane that has what it gives"));
    // Makes each number of `numbers` the step that it counts in `scale`.
    const auto toSteps = [&](Choice& numbers, const Scale& scale) -> std::optional<detail::LocatedError> {
      const auto toStep = [&](std::int64_t& number, const std::string& where) -> std::optional<detail::LocatedError> {
        const auto step = scale.member(number);
        if (!step) return detail::LocatedError{notInScale(scale, number), at + where, choice.at};
        number = *step;
        return std::nullopt;
      };
      for (std::size_t k = 0; k < numbers.cycle.size(); ++k)
        if (auto e = toStep(numbers.cycle[k], "/cycle/" + std::to_string(k))) return e;
      for (std::size_t k = 0; k < numbers.where.size(); ++k)
        if (auto e = toStep(numbers.where[k].use, "/where/" + std::to_string(k) + "/use")) return e;
      if (!numbers.where.empty())
        if (auto e = toStep(numbers.otherwise, "/else")) return e;
      return std::nullopt;
    };
    if (choice.from) {
      auto found = scaleOf(choice.from, *lane->second, beyond(*lane->second, choice.origin, {}), evaluator);
      if (auto* e = std::get_if<Error>(&found)) return detail::LocatedError{std::move(*e), at + "/from", choice.fromAt};
      if (auto e = toSteps(choice, std::get<Scale>(found))) return e;
    }
    std::vector<Onsets> places;
    for (std::size_t k = 0; k < choice.where.size(); ++k) {
      const Accent& in = choice.where[k].in;
      auto place = evaluateAccent(in, meter, lane->second->pulse, evaluator);
      if (auto* e = std::get_if<Error>(&place))
        return detail::LocatedError{std::move(*e), at + "/where/" + std::to_string(k) + "/in", in.at};
      places.push_back(std::get<Onsets>(std::move(place)));
    }
    if (auto e = laterScales(choice.then, choice.origin, *lane->second, at, [&](const Scale& scale) {
          Choice later = given;
          return toSteps(later, scale);
        }))
      return e;
    const auto play = playOf.find(choice.lane);
    if (play == playOf.end()) return std::nullopt;  // silent, so there is nothing to choose for
    Hits& hits = out.lanes[play->second];

    std::vector<std::int64_t> periods;
    for (const Onsets& place : places) periods.push_back(place.period);
    const Written& pattern = written[play->second];
    if (!choice.cycle.empty() && pattern.hits != 0) {
      const std::size_t again = choice.cycle.size() / std::gcd(choice.cycle.size(), pattern.hits);
      const auto period = detail::product(pattern.period, static_cast<std::int64_t>(again));
      if (!period)
        return refuse(entryError(Error::Kind::PeriodTooLong,
                                 "the pattern and the cycle start together again after more pulses than 64 bits hold"));
      periods.push_back(*period);
    }
    auto longer = evaluator.over(hits, periods);
    if (auto* e = std::get_if<Error>(&longer)) return refuse(std::move(*e));
    hits = std::get<Hits>(std::move(longer));
    const std::vector<std::int64_t>& pulses = hits.onsets.pulses;

    std::vector<std::int64_t> taken;  // by each hit
    if (choice.cycle.empty()) {
      taken.assign(pulses.size(), choice.otherwise);
      // From the last to the first, so that the first that holds a hit is what stays.
      for (std::size_t k = places.size(); k-- > 0;) {
        if (auto e = evaluator.countWork(hits.onsets.period)) return refuse(*std::move(e));
        const std::vector<bool> holds = pulsesOf(places[k]);
        for (std::size_t i = 0; i < pulses.size(); ++i)
          if (holds[static_cast<std::size_t>(pulses[i] % places[k].period)])
            taken[i] = choice.where[k].use;
      }
    } else {
      taken.reserve(pulses.size());
      for (std::size_t i = 0; i < pulses.size(); ++i)
        taken.push_back(choice.cycle[i % choice.cycle.size()]);
    }
    if (choice.of == Choice::Of::Step) {
      hits.steps = std::move(taken);
      out.tuned[play->second] = lane->second;
      return std::nullopt;
    }
    std::vector<std::int32_t>& into = choice.of == Choice::Of::Voice ? hits.voices : choice.of == Choice::Of::Length ? hits.lengths : hits.dynamics;
    into.assign(taken.size(), 0);
    std::transform(taken.begin(), taken.end(), into.begin(), [](std::int64_t place) { return static_cast<std::int32_t>(place); });
    if (choice.of == Choice::Of::Length) fixed[play->second].length = true;
    if (choice.of == Choice::Of::Dynamic) fixed[play->second].dynamic = true;
    if (choice.of != Choice::Of::Voice) return std::nullopt;
    if (auto e = countNames(*lane->second)) return refuse(*std::move(e));
    out.chosen[play->second] = lane->second;
    return std::nullopt;
  };

  // A law of a lane, and its `in`, which says what it concerns once the lane's period is known.
  struct Drawn {
    const Law* law;
    std::size_t play, index;
    Onsets in;
  };
  std::vector<Drawn> drawn;
  const auto refuseLaw = [&](const Law& law, Error e) {
    return detail::LocatedError{std::move(e), pointer + "/statements/" + std::to_string(law.statement) + "/law", law.at};
  };
  const auto draw = [&](const Law& law) -> std::optional<detail::LocatedError> {
    const auto lane = lanes.find(law.lane);
    if (lane == lanes.end() || !isWhole(law, *lane->second) || !seed || ((law.loop || law.span) && !meter.written) ||
        !isInOrder(law.then, meter.written != nullptr))
      return refuseLaw(law, entryError(Error::Kind::InvalidArgument,
                                       "a law needs a seed, a lane that has what it draws, and a meter for its loop and its span"));
    if (law.again.has_value() != (part.passage != nullptr))
      return refuseLaw(law, entryError(Error::Kind::InvalidArgument, "a law says what it does again in a passage, and only there"));
    if (!part.passage && !law.like.empty())
      return refuseLaw(law, entryError(Error::Kind::InvalidArgument, "a law is like another in a passage, and only there"));
    // Makes what each of `numbers` counts in `scale` the step it is.
    const auto toSteps = [&](std::vector<Weight>& numbers, const Scale& scale) -> std::optional<detail::LocatedError> {
      for (Weight& each : numbers) {
        const auto step = scale.member(each.of);
        if (!step) {
          auto located = refuseLaw(law, notInScale(scale, each.of));
          located.pointer += "/pitch/" + std::to_string(each.of);
          return located;
        }
        each.of = *step;
      }
      return std::nullopt;
    };
    // The steps that each item of the law's `where` contains, ascending.
    std::vector<std::vector<std::int64_t>> places;
    // Gives each step of `scale` its weight by those, into `into`.
    const auto weigh = [&](const Scale& scale, std::vector<Weight>& into) -> std::optional<detail::LocatedError> {
      const auto count = detail::product(static_cast<std::int64_t>(scale.steps.size()), static_cast<std::int64_t>(places.size()) + 1);
      if (auto e = evaluator.countWork(count.value_or(std::numeric_limits<std::int64_t>::max()))) return refuseLaw(law, *std::move(e));
      std::vector<std::size_t> next(places.size(), 0);  // the first in each that is no lower than the step
      std::int64_t sum = 0;
      for (const std::int64_t step : scale.steps) {
        std::int64_t weight = law.otherwise;
        for (std::size_t k = places.size(); k-- > 0;) {  // the first that holds it is what stays
          while (next[k] < places[k].size() && places[k][next[k]] < step) ++next[k];
          if (next[k] < places[k].size() && places[k][next[k]] == step) weight = law.where[k].weight;
        }
        sum = std::min(sum + weight, chance::kGreatest + 1);
        into.push_back(Weight{step, weight});
      }
      if (sum >= 1 && sum <= chance::kGreatest) return std::nullopt;
      auto located = refuseLaw(law, entryError(Error::Kind::InvalidArgument,
                                               sum == 0 ? "no step that the law may draw has a weight above 0"
                                                        : "the weights of the steps add up to more than " + std::to_string(chance::kGreatest)));
      located.pointer += "/pitch";
      return located;
    };
    std::vector<Weight> weights = law.weights;  // of steps, where they are written as those of members
    if (law.from || law.any || !law.where.empty()) {
      auto found = scaleOf(law.from, *lane->second, law.from ? beyond(*lane->second, law.origin, {}) : 0, evaluator);
      if (auto* e = std::get_if<Error>(&found)) {
        auto located = refuseLaw(law, std::move(*e));
        if (law.from) located.pointer += "/from", located.at = law.fromAt;
        return located;
      }
      const Scale& scale = std::get<Scale>(found);
      if (auto e = toSteps(weights, scale)) return e;
      std::sort(weights.begin(), weights.end(), [](const Weight& a, const Weight& b) { return a.of < b.of; });
      if (law.any)
        for (const std::int64_t step : scale.steps) weights.push_back(Weight{step, 1});
      for (std::size_t k = 0; k < law.where.size(); ++k) {
        const WeightPlace& place = law.where[k];
        auto held = evaluator.within(place.in, lane->second->tuning->low, lane->second->tuning->high, beyond(*lane->second, place.origin, law.origin));
        if (auto* e = std::get_if<Error>(&held))
          return detail::LocatedError{std::move(*e), pointer + "/statements/" + std::to_string(law.statement) + "/law/pitch/where/" + std::to_string(k) + "/in", place.at};
        places.push_back(std::get<std::vector<std::int64_t>>(std::move(held)));
      }
      if (!places.empty())
        if (auto e = weigh(scale, weights)) return e;
    }
    std::optional<Onsets> in;
    if (law.in) {
      auto held = evaluateAccent(*law.in, meter, lane->second->pulse, evaluator);
      if (auto* e = std::get_if<Error>(&held)) {
        auto located = refuseLaw(law, std::move(*e));
        located.pointer += "/in";
        located.at = law.in->at;
        return located;
      }
      in = std::get<Onsets>(std::move(held));
    }
    std::optional<std::int64_t> loop;
    if (law.loop) {
      const auto length = meter.written ? inWholeNotes(meter.evaluated, *law.loop) : std::nullopt;
      const auto steps = length ? std::optional(detail::Steps(Pulse{length->num, length->den}, lane->second->pulse)) : std::nullopt;
      if (steps && steps->y != 1) {
        auto located = refuseLaw(law, entryError(Error::Kind::InvalidArgument,
                                                 "a loop of " + std::to_string(*law.loop) + (*law.loop == 1 ? " bar" : " bars") +
                                                     " is not a whole number of pulses of lane '" + law.lane + "'"));
        located.pointer += "/loop";
        return located;
      }
      if (steps) loop = detail::product(steps->xa, steps->xb);
      if (!loop)
        return refuseLaw(law, entryError(Error::Kind::PeriodTooLong, "working out how long the law's loop is takes more than 64 bits"));
    }
    std::size_t changes = 0;
    if (auto e = laterScales(law.then, law.origin, *lane->second, pointer + "/statements/" + std::to_string(law.statement) + "/law", [&](const Scale& scale) {
          const std::int64_t bar = law.then[changes++].bar;
          std::vector<Weight> later = law.weights;
          if (places.empty()) return toSteps(later, scale);
          auto wrong = weigh(scale, later);
          if (wrong && wrong->error.kind == Error::Kind::InvalidArgument) wrong->error.message += ", from bar " + std::to_string(bar + 1) + " on";
          return wrong;
        }))
      return e;
    std::optional<Moving> moving;
    if (law.span) {
      const auto lines = BarLines::upTo(law.span->to, meter.evaluated, lane->second->pulse);
      if (!lines)
        return refuseLaw(law, entryError(Error::Kind::PeriodTooLong, "working out when the law's span is takes more than 64 bits"));
      // One bar is a/y pulses, so pulse p falls p * y / a bars after the start.
      moving = Moving{*law.to, lines->time(law.span->from), lines->time(law.span->to),
                      lines->y, lines->a * law.span->from, lines->a * (law.span->to - law.span->from)};
    }
    const auto play = playOf.find(law.lane);
    if (play == playOf.end()) return std::nullopt;
    PerformedLaw performed;
    performed.loop = loop;
    performed.moving = moving;
    performed.again = law.again;
    performed.kind = law.kind;
    performed.keep = law.keep;
    performed.key = chance::key(static_cast<std::uint64_t>(*seed), !law.like.empty() ? law.like : part.passage ? part.passage->name : "",
                                law.lane, detail::kLawNames[static_cast<std::size_t>(law.kind)]);
    if (law.kind != Law::Kind::Keep) {
      const bool voices = law.kind == Law::Kind::Voice;
      if (auto e = evaluator.countWork(static_cast<std::int64_t>(weights.size()))) return refuseLaw(law, *std::move(e));
      if (voices)
        if (auto e = countNames(*lane->second)) return refuseLaw(law, *std::move(e));
      std::int64_t sum = 0;
      for (const Weight& each : weights) {
        if (each.weight == 0) continue;
        performed.weights.push_back(each);
        performed.upTo.push_back(sum += each.weight);
      }
      if (voices) out.chosen[play->second] = lane->second;
      if (law.kind == Law::Kind::Pitch) out.tuned[play->second] = lane->second;
      if (law.kind == Law::Kind::Length) fixed[play->second].length = true;
      if (law.kind == Law::Kind::Dynamic) fixed[play->second].dynamic = true;
    }
    if (in) {
      auto longer = evaluator.over(out.lanes[play->second], {in->period});
      if (auto* e = std::get_if<Error>(&longer)) return refuseLaw(law, std::move(*e));
      out.lanes[play->second] = std::get<Hits>(std::move(longer));
      drawn.push_back(Drawn{&law, play->second, out.laws[play->second].size(), *std::move(in)});
    }
    out.laws[play->second].push_back(std::move(performed));
    return std::nullopt;
  };

  auto law = part.laws.begin();
  const auto lawsBefore = [&](std::size_t statement) -> std::optional<detail::LocatedError> {
    for (; law != part.laws.end() && law->statement < statement; ++law)
      if (auto e = draw(*law)) return e;
    return std::nullopt;
  };
  for (const Choice& choice : part.choices) {
    if (auto e = lawsBefore(choice.statement)) return e;
    if (auto e = choose(choice)) return e;
  }
  if (auto e = lawsBefore(std::numeric_limits<std::size_t>::max())) return e;

  for (const Drawn& each : drawn) {
    const Onsets& hits = out.lanes[each.play].onsets;
    if (auto e = evaluator.countWork(hits.period)) return refuseLaw(*each.law, *std::move(e));
    const std::vector<bool> holds = pulsesOf(each.in);
    std::vector<std::int64_t>& concerned = out.laws[each.play][each.index].in.emplace();
    for (const std::int64_t pulse : hits.pulses)
      if (holds[static_cast<std::size_t>(pulse % each.in.period)]) concerned.push_back(pulse);
  }
  return giveNotes();
}

// A break as a lane whose pulse is `lane` meets it. Empty when 64 bits do not hold it.
std::optional<Break> breakOf(const Process& process, const EvaluatedMeter& meter, Pulse lane) {
  const auto bar = inWholeNotes(meter, 1), every = inWholeNotes(meter, process.every),
             length = inWholeNotes(meter, process.length);
  if (!bar || !every || !length) return std::nullopt;
  // One bar is a/b of the lane's pulses, so pulse p falls p * b / a bars after the start.
  const detail::Steps steps(Pulse{bar->num, bar->den}, lane);
  const auto a = detail::product(steps.xa, steps.xb);
  const auto cycle = a ? detail::product(*a, process.every) : std::nullopt;
  if (!steps.y || !cycle) return std::nullopt;
  return Break{*every, *length, *steps.y, *cycle, *a * (process.every - process.length)};
}

// A construction or a reduction of a lane of `onsets` hits, `written` of them in one period of
// the pattern as written. Empty when 64 bits do not hold it.
std::optional<Change> changeOf(const Process& process, const EvaluatedMeter& meter, Pulse lane,
                               std::size_t onsets, std::size_t written) {
  const auto lines = BarLines::upTo(process.to, meter, lane);
  if (!lines) return std::nullopt;
  Change change;
  const bool building = process.type == Process::Type::Construction;
  change.type = building ? Change::Type::Construction : Change::Type::Reduction;
  change.start = lines->time(process.from);
  change.startPulse = lines->pulse(process.from);
  const std::int64_t length = process.to - process.from;
  const auto n = static_cast<std::int64_t>(written);
  change.at.reserve(onsets);
  change.atPulse.reserve(onsets);
  for (std::size_t i = 0; i < onsets; ++i) {
    // Hit k of n is there once k * length / n bars of a construction have passed, rounded
    // up. A reduction is that backwards.
    const std::int64_t k = static_cast<std::int64_t>(i % written) + 1;
    const std::int64_t part = k * (length % n);
    const std::int64_t passed = k * (length / n) + part / n + (part % n != 0 ? 1 : 0);
    const std::int64_t bars = process.from + (building ? passed : length - passed + 1);
    change.at.push_back(lines->time(bars));
    change.atPulse.push_back(lines->pulse(bars));
  }
  return change;
}

// How far apart two offsets are, which may take 64 bits unsigned.
std::uint64_t distance(std::int64_t a, std::int64_t b) {
  const auto x = static_cast<std::uint64_t>(a), y = static_cast<std::uint64_t>(b);
  return a < b ? y - x : x - y;
}

// How many moments a shift from offset `start` has. No more than one falls on each bar.
std::int64_t momentsOf(const Process& process, std::int64_t start) {
  const auto bars = static_cast<std::uint64_t>(process.to - process.from);
  return static_cast<std::int64_t>(std::min(bars, distance(start, process.offset)));
}

// The moments of a shift from offset `start`, added to `out`. False when 64 bits do not hold
// their times.
bool addShifts(const Process& process, std::int64_t start, const EvaluatedMeter& meter, Pulse lane,
               std::vector<Shift>& out) {
  const auto lines = BarLines::upTo(process.to, meter, lane);
  if (!lines) return false;
  const std::int64_t moments = momentsOf(process, start);
  if (moments == 0) return true;
  const auto bars = static_cast<std::uint64_t>(process.to - process.from);
  const std::uint64_t pulses = distance(start, process.offset);
  const auto n = static_cast<std::uint64_t>(moments);
  // Of `bars` and `pulses` the lesser is n. After moment k, k * bars / n bars have passed,
  // rounded up, and the lane has moved k * pulses / n pulses, rounded down. Both are kept
  // as a whole part and a remainder below n, so nothing here passes 64 bits.
  std::uint64_t passed = 0, passedRest = 0, moved = 0, movedRest = 0;
  for (std::int64_t k = 0; k < moments; ++k) {
    passed += bars / n;
    passedRest += bars % n;
    if (passedRest >= n) ++passed, passedRest -= n;
    moved += pulses / n;
    movedRest += pulses % n;
    if (movedRest >= n) ++moved, movedRest -= n;
    const std::int64_t bar =
        process.from + static_cast<std::int64_t>(passed + (passedRest != 0 ? 1 : 0));
    const auto from = static_cast<std::uint64_t>(start);
    const auto offset = static_cast<std::int64_t>(start < process.offset ? from + moved : from - moved);
    out.push_back(Shift{lines->time(bar), offset, lines->pulse(bar)});
  }
  return true;
}

std::optional<detail::LocatedError> evaluateProcesses(const detail::Part& part,
                                                      const std::string& pointer,
                                                      const LanePulses& pulses,
                                                      const std::vector<Written>& written,
                                                      const std::optional<EvaluatedMeter>& meter,
                                                      Evaluator& evaluator,
                                                      detail::EvaluatedPart& out) {
  out.breaks.resize(part.plays.size());
  out.changes.resize(part.plays.size());
  out.shifts.resize(part.plays.size());
  // By the bar each starts at, whatever order the statements are in.
  std::vector<std::multimap<std::int64_t, Change>> changes(part.plays.size());
  std::unordered_map<std::string, std::size_t> playOf;
  for (std::size_t i = 0; i < part.plays.size() && !part.processes.empty(); ++i)
    playOf.emplace(part.plays[i].lane, i);
  // Where each lane's shifts end up, so that each can start from the one before it.
  std::vector<std::map<std::int64_t, std::int64_t>> offsets(part.plays.size());
  std::vector<std::multimap<std::int64_t, std::vector<Shift>>> shifts(part.plays.size());
  for (const Process& process : part.processes)
    if (process.type == Process::Type::PhaseShiftLock)
      for (const std::string& lane : process.lanes)
        if (const auto play = playOf.find(lane); play != playOf.end())
          offsets[play->second].emplace(process.from, process.offset);
  for (const Process& process : part.processes) {
    const auto refuse = [&](Error e) {
      return detail::LocatedError{
          std::move(e), pointer + "/statements/" + std::to_string(process.statement) + "/process",
          process.at};
    };
    // `read` refuses these; a Document built in code may hold them.
    const bool isBreak = process.type == Process::Type::Break;
    if (!meter || (isBreak ? process.length < 1 || process.length >= process.every
                           : process.from < 0 || process.to <= process.from))
      return refuse(entryError(Error::Kind::InvalidArgument,
                               "a process needs a meter, and lengths in order"));
    if (auto e = evaluator.countWork(static_cast<std::int64_t>(process.lanes.size()) + 1))
      return refuse(*std::move(e));
    for (const std::string& lane : process.lanes) {
      const auto play = playOf.find(lane);
      const auto pulse = pulses.find(lane);
      if (play == playOf.end() || pulse == pulses.end()) continue;  // silent already
      const std::size_t i = play->second;
      bool fits = false;
      if (isBreak) {
        const auto made = breakOf(process, *meter, pulse->second);
        fits = made.has_value();
        if (made) out.breaks[i].push_back(*made);
      } else if (process.type == Process::Type::PhaseShiftLock) {
        const auto here = offsets[i].lower_bound(process.from);
        const std::int64_t start = here == offsets[i].begin() ? 0 : std::prev(here)->second;
        // Four numbers of 64 bits for each moment.
        const auto work = detail::product(momentsOf(process, start), 4);
        if (auto e = evaluator.countWork(work.value_or(std::numeric_limits<std::int64_t>::max())))
          return refuse(*std::move(e));
        std::vector<Shift> made;
        fits = addShifts(process, start, *meter, pulse->second, made);
        shifts[i].emplace(process.from, std::move(made));
      } else {
        const std::size_t onsets = out.lanes[i].onsets.pulses.size();
        // Three numbers of 64 bits for each hit.
        if (auto e = evaluator.countWork(3 * static_cast<std::int64_t>(onsets)))
          return refuse(*std::move(e));
        auto made = changeOf(process, *meter, pulse->second, onsets, written[i].hits);
        fits = made.has_value();
        if (made) changes[i].emplace(process.from, *std::move(made));
      }
      if (!fits)
        return refuse(entryError(Error::Kind::PeriodTooLong,
                                 "working out when the process acts takes more than 64 bits"));
    }
  }
  for (std::size_t i = 0; i < changes.size(); ++i)
    for (auto& [from, change] : changes[i]) out.changes[i].push_back(std::move(change));
  for (std::size_t i = 0; i < shifts.size(); ++i)
    for (const auto& [from, moments] : shifts[i])
      out.shifts[i].insert(out.shifts[i].end(), moments.begin(), moments.end());
  return std::nullopt;
}

// Each lane of the part that changes, as it is from each of its changes on. Every pattern has been
// found right; what may be left to refuse is how long a lane so made is, and the work of making it.
std::optional<detail::LocatedError> evaluateChanges(const detail::Part& part,
                                                    const std::optional<std::int64_t>& seed,
                                                    const std::string& pointer,
                                                    const LanePulses& pulses,
                                                    const LanesByName& lanes,
                                                    const MeterInForce& meter,
                                                    Evaluator& evaluator,
                                                    detail::EvaluatedPart& out) {
  out.then.resize(part.plays.size());
  // What concerns each lane that changes. The bars are those of all its statements together.
  struct Mine {
    std::set<std::int64_t> bars;
    std::vector<const Choice*> choices;
    std::vector<const Law*> laws;
    std::vector<const Process*> processes;
  };
  std::unordered_map<std::string, Mine> changing;
  const auto note = [&](const std::string& lane, const std::vector<Then>& then) {
    if (then.empty()) return;
    for (const Then& each : then) changing[lane].bars.insert(each.bar);
  };
  for (const Play& play : part.plays) note(play.lane, play.then);
  for (const Choice& choice : part.choices) note(choice.lane, choice.then);
  for (const Law& law : part.laws) note(law.lane, law.then);
  if (changing.empty()) return std::nullopt;
  const auto mineOf = [&](const std::string& lane) {
    const auto found = changing.find(lane);
    return found == changing.end() ? nullptr : &found->second;
  };
  for (const Choice& choice : part.choices)
    if (Mine* mine = mineOf(choice.lane)) mine->choices.push_back(&choice);
  for (const Law& law : part.laws)
    if (Mine* mine = mineOf(law.lane)) mine->laws.push_back(&law);
  for (const Process& process : part.processes)
    for (const std::string& lane : process.lanes)
      if (Mine* mine = mineOf(lane)) mine->processes.push_back(&process);

  // The one of `then` in force from `bar` on, or null before the first.
  const auto inForce = [](const std::vector<Then>& then, std::int64_t bar) -> const Then* {
    const auto next = std::upper_bound(then.begin(), then.end(), bar, [](std::int64_t b, const Then& t) { return b < t.bar; });
    return next == then.begin() ? nullptr : &*std::prev(next);
  };
  for (std::size_t i = 0; i < part.plays.size(); ++i) {
    const Play& play = part.plays[i];
    const Mine* mine = mineOf(play.lane);
    const auto lane = lanes.find(play.lane);
    if (!mine || lane == lanes.end()) continue;
    const auto refuse = [&](Error e) {
      return detail::LocatedError{std::move(e), pointer + "/statements/" + std::to_string(play.statement) + "/play", play.at};
    };
    const auto lines = BarLines::upTo(*mine->bars.rbegin(), meter.evaluated, lane->second->pulse);
    if (!lines) return refuse(entryError(Error::Kind::PeriodTooLong, "working out when the lane changes takes more than 64 bits"));
    // What each stretch goes through: the lane's statements, and the names that say where they are and what plays.
    std::int64_t copied = 64 + static_cast<std::int64_t>(play.lane.size() + play.accents.size());
    const auto name = static_cast<std::int64_t>(part.passage ? part.passage->name.size() : 0);
    const auto statements = static_cast<std::int64_t>(1 + mine->choices.size() + mine->laws.size() + mine->processes.size());
    copied += statements * (name + static_cast<std::int64_t>(play.lane.size()) + 16);
    for (const Choice* choice : mine->choices) copied += static_cast<std::int64_t>(choice->cycle.size() + choice->where.size());
    for (const Law* law : mine->laws) copied += static_cast<std::int64_t>(law->weights.size() + law->where.size());
    // The lane's statements, which each stretch gives the patterns in force in it.
    std::vector<Play> plays{play};
    plays[0].then.clear();
    std::vector<Choice> choices;
    for (const Choice* choice : mine->choices) choices.push_back(*choice), choices.back().then.clear();
    std::vector<Law> laws;
    for (const Law* law : mine->laws) {
      laws.push_back(*law), laws.back().then.clear();
      // A change of scale may bring an origin of its own, which the weights are not counted from.
      for (WeightPlace& place : laws.back().where)
        if (!place.origin) place.origin = law->origin ? law->origin : lane->second->tuning ? lane->second->tuning->origin : std::nullopt;
    }
    std::vector<Process> processes;
    for (const Process* process : mine->processes) {
      Process& one = processes.emplace_back();
      one.statement = process->statement;
      one.type = process->type;
      one.lanes = {play.lane};
      one.every = process->every;
      one.length = process->length;
      one.from = process->from;
      one.to = process->to;
      one.offset = process->offset;
      one.at = process->at;
    }
    const detail::Part stretch{part.passage, plays, processes, choices, laws};
    for (const std::int64_t bar : mine->bars) {
      if (auto e = evaluator.countWork(copied)) return refuse(*std::move(e));
      if (const Then* now = inForce(play.then, bar)) plays[0].pattern = now->pattern;
      for (std::size_t k = 0; k < choices.size(); ++k)
        if (const Then* now = inForce(mine->choices[k]->then, bar)) choices[k].from = now->pattern, choices[k].origin = now->origin ? now->origin : mine->choices[k]->origin;
      for (std::size_t k = 0; k < laws.size(); ++k)
        if (const Then* now = inForce(mine->laws[k]->then, bar)) laws[k].from = now->pattern, laws[k].origin = now->origin ? now->origin : mine->laws[k]->origin;
      detail::Later later{lines->time(bar), lines->pulse(bar), {}};
      std::vector<Written> written;
      if (auto e = evaluatePlays(plays, pointer, pulses, meter, evaluator, later.part.lanes, written)) return e;
      if (auto e = evaluateChoices(stretch, seed, pointer, lanes, meter, written, evaluator, later.part)) return e;
      if (auto e = evaluateProcesses(stretch, pointer, pulses, written, out.meter, evaluator, later.part)) return e;
      out.then[i].push_back(std::move(later));
    }
  }
  return std::nullopt;
}

// The laws that the cells of the document's grid are, each given to its entry, which is placed already.
std::optional<detail::LocatedError> giveLaws(const Document& doc, const LanePulses& pulses, Evaluator& evaluator,
                                             detail::EvaluatedDocument& out) {
  if (!doc.grid) return std::nullopt;
  const Grid& grid = *doc.grid;
  const auto refuse = [&](const char* reason) {
    return detail::LocatedError{entryError(Error::Kind::InvalidArgument, reason), "/grid", grid.at};
  };
  // `read` refuses all of these; a Document built in code may hold them.
  if (doc.arrangement.empty() || !doc.seed) return refuse("a grid needs an arrangement and a seed");
  std::unordered_map<std::string, const Grid::Row*> rows;
  for (const Grid::Row& row : grid.rows)
    if (!pulses.count(row.lane) || row.cells.size() != out.arrangement.size() || !rows.emplace(row.lane, &row).second)
      return refuse("a grid has one row at most for each lane, with a cell for each section");
  std::unordered_map<std::string, std::set<std::string_view>> played, kept;  // the lanes, by passage
  for (const Passage& passage : doc.passages) {
    for (const Play& play : passage.plays) played[passage.name].insert(play.lane);
    for (const Law& law : passage.laws)
      if (law.kind == Law::Kind::Keep) kept[passage.name].insert(law.lane);
  }
  for (const Lane& lane : doc.lanes) {
    const auto row = rows.find(lane.name);
    if (row == rows.end()) continue;
    std::size_t e = 0;        // the entry that section `i` is of
    std::int64_t before = 0;  // sections of it that are done
    for (std::size_t i = 0; i < out.arrangement.size(); ++i, ++before) {
      if (before == doc.arrangement[e].times) ++e, before = 0;
      const std::optional<Grid::Cell>& cell = row->second->cells[i];
      if (!cell) continue;
      const Entry& entry = doc.arrangement[e];
      if (!isChance(cell->keep) || (cell->to && !isChance(*cell->to)) || kept[entry.passage].count(lane.name))
        return refuse("a cell of a grid is a chance or two, for a lane whose hits its passage does not keep by a law");
      if (!played[entry.passage].count(lane.name)) continue;
      PlacedPassage& placed = out.arrangement[i];
      // Each holds the lane's name, and its key is made from both.
      auto error = evaluator.countWork(static_cast<std::int64_t>(lane.name.size() + entry.passage.size()) + 32);
      PerformedLaw law;
      law.keep = cell->keep;
      law.again = grid.again;
      law.key = chance::key(static_cast<std::uint64_t>(*doc.seed), entry.passage, lane.name,
                            detail::kLawNames[static_cast<std::size_t>(Law::Kind::Keep)]);
      if (cell->to && !error) {
        const detail::Steps steps(Pulse{placed.length.num, placed.length.den}, lane.pulse);
        const auto count = detail::product(steps.xa, steps.xb);
        if (count) law.moving = Moving{*cell->to, Time{}, placed.length, 1, 0, *count};
        else error = entryError(Error::Kind::PeriodTooLong, "counting the pulses over which a chance moves takes more than 64 bits");
      }
      if (error) return detail::LocatedError{*std::move(error), "/arrangement/" + std::to_string(e), entry.at};
      placed.laws.push_back(GivenLaw{lane.name, std::move(law)});
    }
  }
  return std::nullopt;
}

// Each entry's start and length, the length judged against every lane its passage plays.
std::optional<detail::LocatedError> placeEntries(const Document& doc, const LanePulses& pulses,
                                                 Evaluator& evaluator,
                                                 detail::EvaluatedDocument& out) {
  std::unordered_map<std::string, std::size_t> passages;
  for (std::size_t i = 0; i < doc.passages.size(); ++i) passages.emplace(doc.passages[i].name, i);
  std::vector<std::int64_t> playings(doc.passages.size());  // of each passage, so far
  Time start;
  for (std::size_t i = 0; i < doc.arrangement.size(); ++i) {
    const Entry& entry = doc.arrangement[i];
    const auto refuse = [&](Error e) {
      return detail::LocatedError{std::move(e), "/arrangement/" + std::to_string(i), entry.at};
    };
    const auto found = passages.find(entry.passage);
    const auto of = pulses.find(entry.of);
    const bool inBars = entry.of.empty() && !entry.length;
    // `read` refuses all of these; a Document built in code may hold them.
    if (found == passages.end() || entry.count < 1 || entry.times < 1 ||
        (entry.length ? entry.length->num < 1 || entry.length->den < 1 : !inBars && of == pulses.end()) ||
        (inBars && !out.parts[found->second].meter))
      return refuse(entryError(Error::Kind::InvalidArgument, "an entry needs a passage and a length"));
    const std::vector<Play>& plays = doc.passages[found->second].plays;
    if (auto e = evaluator.countWork(static_cast<std::int64_t>(plays.size()) + 1))
      return refuse(*std::move(e));

    const std::int64_t shared = entry.length ? std::gcd(entry.length->num, entry.length->den) : 1;  // `read` leaves 1
    const std::optional<Time> length =
        entry.length ? std::optional<Time>(Time{entry.length->num / shared, entry.length->den / shared})
        : inBars     ? inWholeNotes(*out.parts[found->second].meter, entry.count)
                     : detail::repeated(Time{of->second.num, of->second.den}, entry.count);
    std::optional<Time> end = length ? detail::added(start, *length) : std::nullopt;
    const auto tooLate = [&] {
      return refuse(entryError(Error::Kind::PeriodTooLong,
                               "working out when the passage '" + entry.passage +
                                   "' ends takes more than 64 bits"));
    };
    if (!end) return tooLate();
    for (const Play& play : plays) {
      const auto pulse = pulses.find(play.lane);
      if (pulse == pulses.end() ||
          detail::Steps(Pulse{length->num, length->den}, pulse->second).y == 1)
        continue;
      Error e = entryError(Error::Kind::PassageLength,
                           "the passage '" + entry.passage + "' lasts " + std::to_string(length->num) + "/" + std::to_string(length->den) +
                               " of a whole note, which is not a whole number of pulses of lane '" +
                               play.lane + "'");
      e.name = entry.passage;
      e.lane = play.lane;
      return refuse(std::move(e));
    }
    // A short text can ask for any number of sections, and each is held, with its passage's name.
    constexpr std::int64_t kSection = 256;
    if (entry.times > 1)
      if (auto e = evaluator.countWork(detail::product(entry.times - 1, kSection).value_or(std::numeric_limits<std::int64_t>::max())))
        return refuse(*std::move(e));
    for (std::int64_t section = 0; section < entry.times; ++section) {
      if (section > 0) end = detail::added(start, *length);
      if (!end) return tooLate();
      out.arrangement.push_back(PlacedPassage{entry.passage, start, *length, playings[found->second]++, {}});
      start = *end;
    }
  }
  return std::nullopt;
}

}  // namespace

namespace detail {

std::optional<Pulse> parseUnit(std::string_view text) {
  constexpr std::string_view after = " octave";
  if (text.size() < after.size() || text.substr(text.size() - after.size()) != after) return std::nullopt;
  return parsePulse(text.substr(0, text.size() - after.size()));
}

std::optional<std::int32_t> parseNote(std::string_view text) {
  static constexpr std::array<std::int32_t, 7> kAbove = {9, 11, 0, 2, 4, 5, 7};  // A to G, above their octave's C
  if (text.size() < 2 || text.size() > 3 || text[0] < 'A' || text[0] > 'G' || text.back() < '0' || text.back() > '9') return std::nullopt;
  std::int32_t note = kAbove[static_cast<std::size_t>(text[0] - 'A')] + 12 * (text.back() - '4');
  if (text.size() == 3) {
    if (text[1] != '#' && text[1] != 'b') return std::nullopt;
    note += text[1] == '#' ? 1 : -1;
  }
  if (note < -48 || note > 71) return std::nullopt;  // Cb0 and B#9
  return note;
}

std::optional<std::int64_t> unitsAbove(const Tuning& lane, std::int32_t note) {
  if (!lane.origin || lane.unit.num < 1 || lane.unit.den < 1) return std::nullopt;
  const std::int64_t semitones = static_cast<std::int64_t>(*lane.origin) - note, n = semitones < 0 ? -semitones : semitones;
  const std::int64_t shared = std::gcd(n, std::int64_t{12}), by = 12 / shared;
  // n / 12 of an octave over num / den, each in lowest terms, is whole when both of these are.
  if (n / shared % lane.unit.num != 0 || lane.unit.den % by != 0) return std::nullopt;
  const auto a = static_cast<std::uint64_t>(n / shared / lane.unit.num), b = static_cast<std::uint64_t>(lane.unit.den / by);
  const std::uint64_t most = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) + (semitones < 0 ? 1 : 0);
  if (a > most / b) return std::nullopt;
  return static_cast<std::int64_t>(semitones < 0 ? 0 - a * b : a * b);
}

std::vector<Part> partsOf(const Document& doc) {
  std::vector<Part> parts;
  if (doc.arrangement.empty()) parts.push_back(Part{nullptr, doc.plays, doc.processes, doc.choices, doc.laws});
  else
    for (const Passage& passage : doc.passages)
      parts.push_back(Part{&passage, passage.plays, passage.processes, passage.choices, passage.laws});
  return parts;
}

std::variant<EvaluatedDocument, LocatedError> evaluateDocument(const Document& doc,
                                                               Evaluator& evaluator) {
  EvaluatedDocument out;
  const LanePulses pulses = pulsesOf(doc);
  const LanesByName lanes = lanesOf(doc);
  MeterInForce shared;
  if (doc.meter)
    if (auto e = evaluateMeter(*doc.meter, "/meter", evaluator, shared)) return *std::move(e);
  for (const Part& part : partsOf(doc)) {
    const std::string base = part.passage ? "/passages/" + part.passage->name : "";
    MeterInForce own;
    const bool hasOwn = part.passage && part.passage->meter;
    if (hasOwn)
      if (auto e = evaluateMeter(*part.passage->meter, base + "/meter", evaluator, own))
        return *std::move(e);
    const MeterInForce& meter = hasOwn ? own : shared;
    // Every pointer and every refusal of a statement holds the passage's name.
    if (part.passage)
      for (std::size_t i = 0; i < part.plays.size() + part.processes.size() + part.choices.size() + part.laws.size(); ++i)
        if (auto e = evaluator.countWork(static_cast<std::int64_t>(part.passage->name.size())))
          return LocatedError{*std::move(e), base, part.passage->at};
    EvaluatedPart evaluated;
    if (meter.written) {
      // Each part holds a copy, which many short passages could otherwise make vast.
      if (auto e = evaluator.countWork(static_cast<std::int64_t>(meter.evaluated.weights.size())))
        return part.passage ? LocatedError{*std::move(e), base, part.passage->at}
                            : LocatedError{*std::move(e), "/meter", meter.written->at};
      evaluated.meter = meter.evaluated;
    }
    std::vector<Written> written;  // of each play
    if (auto e = evaluatePlays(part.plays, base, pulses, meter, evaluator, evaluated.lanes, written))
      return *std::move(e);
    if (auto e = evaluateChoices(part, doc.seed, base, lanes, meter, written, evaluator, evaluated))
      return *std::move(e);
    if (auto e = evaluateProcesses(part, base, pulses, written, evaluated.meter, evaluator, evaluated))
      return *std::move(e);
    if (auto e = evaluateChanges(part, doc.seed, base, pulses, lanes, meter, evaluator, evaluated))
      return *std::move(e);
    out.parts.push_back(std::move(evaluated));
  }
  for (std::size_t i = 0; i < doc.patternOrder.size(); ++i) {
    const std::string& name = doc.patternOrder[i];
    auto e = std::optional<Error>();
    if (doc.patterns.count(name)) {
      e = evaluator.evaluateName(name);
    } else {  // only in a Document built in code
      e.emplace();
      e->kind = Error::Kind::UnknownName;
      e->name = name;
      e->message = "patternOrder names no pattern '" + name + "'";
    }
    if (e) {
      // A Document built in code may leave the positions out.
      const Position at = i < doc.patternsAt.size() ? doc.patternsAt[i] : Position{};
      return LocatedError{std::move(*e), "/patterns/" + json::pointerToken(name), at};
    }
  }
  if (auto e = placeEntries(doc, pulses, evaluator, out)) return *std::move(e);
  if (auto e = giveLaws(doc, pulses, evaluator, out)) return *std::move(e);
  return out;
}

std::vector<Missing> missingFrom(const Document& doc, const Capabilities& caps,
                                 const EvaluatedDocument& evaluated, const Evaluator& evaluator) {
  std::vector<Missing> missing;
  const auto laneCount = static_cast<std::int64_t>(doc.lanes.size());
  if (caps.maxLanes && laneCount > *caps.maxLanes)
    missing.push_back(Missing{std::nullopt, "", "lanes", "", laneCount, *caps.maxLanes});
  if (!doc.arrangement.empty() && !caps.arrangement)
    missing.push_back(Missing{std::nullopt, "", "arrangement", "", 0, 0});
  if (caps.arrangement) {
    const auto atMost = [&](const char* what, std::size_t count, std::optional<std::int64_t> limit) {
      const auto needs = static_cast<std::int64_t>(count);
      if (limit && needs > *limit)
        missing.push_back(Missing{std::nullopt, "", what, "", needs, *limit});
    };
    atMost("passages", doc.passages.size(), caps.maxPassages);
    atMost("entries", evaluated.arrangement.size(), caps.maxEntries);
    if (doc.grid && !caps.grid) missing.push_back(Missing{std::nullopt, "", "grid", "", 0, 0});
    if (doc.grid && caps.grid) {
      bool keeps = false, moves = false;  // whether any cell does
      for (const Grid::Row& row : doc.grid->rows)
        for (const std::optional<Grid::Cell>& cell : row.cells) {
          keeps = keeps || cell;
          moves = moves || (cell && cell->to);
        }
      const std::string kind = detail::kLawNames[static_cast<std::size_t>(Law::Kind::Keep)];
      if (keeps && !caps.laws.count(kind)) missing.push_back(Missing{std::nullopt, "", "law", kind, 0, 0});
      if (moves && !caps.movingKeep) missing.push_back(Missing{std::nullopt, "", "moving-keep", "", 0, 0});
    }
  }

  // Each name comes after the names it refers to, so their lists are ready.
  std::unordered_map<std::string, Operators> ofNames;
  for (const std::string& name : evaluator.evaluatedNames()) {
    Operators ops;
    addOperators(doc.patterns.at(name), ofNames, ops);
    ofNames.emplace(name, std::move(ops));
  }
  const LanePulses pulses = pulsesOf(doc);
  const LanesByName lanes = lanesOf(doc);

  const std::vector<Part> parts = partsOf(doc);
  for (std::size_t part = 0; part < parts.size(); ++part) {
    const std::vector<Play>& plays = parts[part].plays;
    const std::size_t before = missing.size();
    const auto lacksOperators = [&](std::size_t statement, const std::string& lane,
                                    const Operators& used) {
      for (Pattern::Op op : used) {
        const std::string name = kOperatorNames[static_cast<std::size_t>(op)];
        if (!caps.operators.count(name))
          missing.push_back(Missing{statement, lane, "operator", name, 0, 0});
      }
    };
    const auto ofProcess = [&](const Process& process) {
      const std::string name = detail::kProcessNames[static_cast<std::size_t>(process.type)];
      const bool one = process.type != Process::Type::Break && !process.lanes.empty();
      if (!caps.processes.count(name))
        missing.push_back(
            Missing{process.statement, one ? process.lanes[0] : "", "process", name, 0, 0});
    };
    // What it takes to give the hits of `lane` different steps, or else different voices.
    const auto lacksSounds = [&](std::size_t statement, const Lane& lane, bool steps) {
      const auto lacks = [&](const char* what, std::string name, std::int64_t needs, std::int64_t limit) {
        missing.push_back(Missing{statement, lane.name, what, std::move(name), needs, limit});
      };
      if (steps) {
        const Tuning& tuning = *lane.tuning;
        if (tuning.origin && !(caps.pitch && caps.pitch->notes)) return lacks("pitch-origin", "", 0, 0);
        if (!caps.pitch) return lacks("pitch", "", 0, 0);
        const std::vector<Pulse>& units = caps.pitch->units;
        if (!caps.pitch->anyUnit && std::find(units.begin(), units.end(), tuning.unit) == units.end())
          lacks("pitch-unit", toString(tuning.unit) + " octave", 0, 0);
        std::int64_t low = caps.pitch->low, high = caps.pitch->high;
        if (tuning.origin) {
          low = furthestStep(caps.pitch->notes->first - *tuning.origin, tuning.unit, true);
          high = furthestStep(caps.pitch->notes->second - *tuning.origin, tuning.unit, false);
        }
        if (tuning.low < low) lacks("pitch-range", "", tuning.low, low);
        if (tuning.high > high) lacks("pitch-range", "", tuning.high, high);
        return;
      }
      const auto voices = static_cast<std::int64_t>(lane.voices.size());
      if (voices > caps.maxVoices) lacks("voices", "", voices, caps.maxVoices);
    };
    // Whether what a lane's steps take is told by its play, each of its hits being a note.
    const auto hasOrigin = [&](const Lane& lane) { return lane.tuning && lane.tuning->origin; };
    const auto ofChoice = [&](const Choice& choice) {
      Operators used;
      if (choice.from) addOperators(*choice.from, ofNames, used);
      for (const Choice::Place& place : choice.where)
        if (place.in.pattern) addOperators(*place.in.pattern, ofNames, used);
      for (const Then& each : choice.then) addOperators(each.pattern, ofNames, used);
      lacksOperators(choice.statement, choice.lane, used);
      const Lane& lane = *lanes.at(choice.lane);
      const bool steps = choice.of == Choice::Of::Step;
      if (steps ? !hasOrigin(lane) : choice.of == Choice::Of::Voice) lacksSounds(choice.statement, lane, steps);
    };
    const auto ofLaw = [&](const Law& law) {
      Operators used;
      if (law.in && law.in->pattern) addOperators(*law.in->pattern, ofNames, used);
      if (law.from) addOperators(*law.from, ofNames, used);
      for (const WeightPlace& place : law.where) addOperators(place.in, ofNames, used);
      for (const Then& each : law.then) addOperators(each.pattern, ofNames, used);
      lacksOperators(law.statement, law.lane, used);
      const Lane& lane = *lanes.at(law.lane);
      const bool steps = law.kind == Law::Kind::Pitch;
      if (steps ? !hasOrigin(lane) : law.kind == Law::Kind::Voice) lacksSounds(law.statement, lane, steps);
      const std::string kind = detail::kLawNames[static_cast<std::size_t>(law.kind)];
      if (!caps.laws.count(kind)) missing.push_back(Missing{law.statement, law.lane, "law", kind, 0, 0});
      if (law.to && !caps.movingKeep) missing.push_back(Missing{law.statement, law.lane, "moving-keep", "", 0, 0});
    };
    // Plays, processes, choices and laws are each in statement order; the refusals of all are too.
    auto process = parts[part].processes.begin();
    auto choice = parts[part].choices.begin();
    auto law = parts[part].laws.begin();
    constexpr std::size_t kNone = std::numeric_limits<std::size_t>::max();
    const auto othersBefore = [&](std::size_t statement) {
      for (;;) {
        const std::size_t p = process != parts[part].processes.end() ? process->statement : kNone;
        const std::size_t c = choice != parts[part].choices.end() ? choice->statement : kNone;
        const std::size_t l = law != parts[part].laws.end() ? law->statement : kNone;
        if (std::min({p, c, l}) >= statement) return;
        if (p < std::min(c, l)) ofProcess(*process++);
        else if (c < l) ofChoice(*choice++);
        else ofLaw(*law++);
      }
    };
    for (std::size_t i = 0; i < plays.size(); ++i) {
      const Play& p = plays[i];
      othersBefore(p.statement);
      Operators used;
      addOperators(p.pattern, ofNames, used);
      for (const Accent& accent : p.accents)
        if (accent.pattern) addOperators(*accent.pattern, ofNames, used);
      for (const Then& each : p.then) addOperators(each.pattern, ofNames, used);
      lacksOperators(p.statement, p.lane, used);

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
        const auto periodOf = [](const EvaluatedPart& of, std::size_t lane) {
          return shortestPeriod(of.lanes[lane], of.changes[lane], of.laws[lane]);
        };
        std::int64_t period = periodOf(evaluated.parts[part], i);
        for (const Later& later : evaluated.parts[part].then[i]) period = std::max(period, periodOf(later.part, 0));
        if (period > *caps.maxPeriod)
          missing.push_back(Missing{p.statement, p.lane, "period", "", period, *caps.maxPeriod});
      }
      const auto changes = static_cast<std::int64_t>(evaluated.parts[part].then[i].size());
      if (changes > caps.maxChanges) missing.push_back(Missing{p.statement, p.lane, "changes", "", changes, caps.maxChanges});
      const auto lane = lanes.find(p.lane);
      if (lane != lanes.end() && hasOrigin(*lane->second)) lacksSounds(p.statement, *lane->second, true);
      if (lane != lanes.end() && !lane->second->lengths.empty() && !caps.lengths) missing.push_back(Missing{p.statement, p.lane, "lengths", "", 0, 0});
      if (lane != lanes.end() && !lane->second->dynamics.empty() && !caps.dynamics) missing.push_back(Missing{p.statement, p.lane, "dynamics", "", 0, 0});
    }
    othersBefore(kNone);
    if (parts[part].passage)
      for (std::size_t i = before; i < missing.size(); ++i)
        missing[i].passage = parts[part].passage->name;
  }
  return missing;
}

}  // namespace detail

Result<std::vector<Missing>> check(const Document& doc, const Capabilities& caps, Limits limits) {
  Evaluator evaluator(doc.patterns, limits);
  auto evaluated = detail::evaluateDocument(doc, evaluator);
  if (auto* e = std::get_if<detail::LocatedError>(&evaluated)) return std::move(e->error);
  return detail::missingFrom(doc, caps, std::get<detail::EvaluatedDocument>(evaluated), evaluator);
}

std::string describe(const Missing& m) {
  if (m.unsupported == "process")
    return (m.passage.empty() ? "" : "in passage '" + m.passage + "', ") + "statement " +
           (m.statement ? std::to_string(*m.statement) : "") + " is a process of type '" + m.name +
           "', which this engine does not support";
  const std::string lane =
      (m.passage.empty() ? "" : "in passage '" + m.passage + "', ") + "lane '" + m.lane + "'";
  const std::string limit = "; this engine's limit is " + std::to_string(m.limit);
  if (m.unsupported == "lanes")
    return "the document has " + std::to_string(m.needs) + " lanes" + limit;
  if (m.unsupported == "passages")
    return "the document has " + std::to_string(m.needs) + " passages" + limit;
  if (m.unsupported == "entries")
    return "the document's arrangement has " + std::to_string(m.needs) + " entries" + limit;
  if (m.unsupported == "arrangement")
    return "the document has an arrangement, which this engine does not support";
  if (m.unsupported == "grid") return "the document has a grid of chances, which this engine does not support";
  if (m.unsupported == "law" && !m.statement)
    return "the document's grid is of laws of the kind '" + m.name + "', which this engine does not support";
  if (m.unsupported == "moving-keep")
    return (m.statement ? lane + " has a law whose" : std::string("the document's grid has a cell whose")) +
           " chance moves, which this engine does not support";
  if (m.unsupported == "period")
    return lane + " needs a period of " + std::to_string(m.needs) + " pulses" + limit;
  if (m.unsupported == "changes")
    return lane + " changes " + (m.needs == 1 ? "once" : std::to_string(m.needs) + " times") + " as it plays" + limit;
  if (m.unsupported == "accent-levels")
    return lane + " has " + std::to_string(m.needs) + " accent levels" + limit;
  if (m.unsupported == "voices")
    return lane + " chooses among " + std::to_string(m.needs) + " voices" + limit;
  if (m.unsupported == "law")
    return lane + " has a law of the kind '" + m.name + "', which this engine does not support";
  if (m.unsupported == "lengths") return lane + " says how long its notes last, which this engine does not support";
  if (m.unsupported == "dynamics") return lane + " says how loud its notes are, which this engine does not support";
  if (m.unsupported == "pitch-origin") return lane + " plays notes, counted from an origin, which this engine does not support";
  if (m.unsupported == "pitch") return lane + " is tuned, which this engine does not support";
  if (m.unsupported == "pitch-unit")
    return lane + " is tuned in steps of " + m.name + ", which this engine does not support";
  if (m.unsupported == "pitch-range")
    return lane + " is tuned as far as step " + std::to_string(m.needs) + limit;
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

  static const char* const kKeys[] = {"capabilitiesVersion", "operators", "accent", "accentLevels", "arrangement",
                                      "processes", "maxLanes", "maxPeriod", "maxPassages", "maxEntries", "pulses", "maxVoices", "pitch", "laws", "lengths", "dynamics", "maxChanges", "movingKeep", "grid"};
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
      version->integer > 7)
    return refuse("/capabilitiesVersion", "capabilitiesVersion must be an integer from 1 to 7");
  if (version->integer == 1 && find("accentLevels"))
    return refuse("/accentLevels", "accentLevels needs capabilitiesVersion 2");
  if (version->integer == 1 && find("arrangement"))
    return refuse("/arrangement", "arrangement needs capabilitiesVersion 2");
  for (const char* key : {"processes", "maxPassages", "maxEntries"})
    if (version->integer < 3 && find(key))
      return refuse("/" + std::string(key), std::string(key) + " needs capabilitiesVersion 3");

  for (const char* key : {"maxVoices", "pitch"})
    if (version->integer < 4 && find(key))
      return refuse("/" + std::string(key), std::string(key) + " needs capabilitiesVersion 4");
  if (version->integer < 5 && find("laws")) return refuse("/laws", "laws needs capabilitiesVersion 5");

  for (const char* key : {"lengths", "dynamics"})
    if (version->integer < 6 && find(key))
      return refuse("/" + std::string(key), std::string(key) + " needs capabilitiesVersion 6");

  for (const char* key : {"maxChanges", "movingKeep", "grid"})
    if (version->integer < 7 && find(key))
      return refuse("/" + std::string(key), std::string(key) + " needs capabilitiesVersion 7");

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
    if (version->integer < 7 && v.text == "moduli") return refuse(ptr, "'moduli' needs capabilitiesVersion 7");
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
  if (const Value* v = find("maxChanges")) {
    if (v->type != Value::Type::Integer || v->integer < 0)
      return refuse("/maxChanges", "maxChanges must be an integer of 0 or more");
    caps.maxChanges = v->integer;
  }
  if (const Value* v = find("maxVoices")) {
    if (v->type != Value::Type::Integer || v->integer < 1)
      return refuse("/maxVoices", "maxVoices must be a positive integer");
    caps.maxVoices = v->integer;
  }
  if (const Value* v = find("pitch")) {
    const Value *units = nullptr, *range = nullptr, *notes = nullptr;
    if (v->type != Value::Type::Object) return refuse("/pitch", "pitch must be an object");
    for (const auto& m : v->members) {
      if (m.key == "units") units = &m.value;
      else if (m.key == "range") range = &m.value;
      else if (m.key == "notes" && version->integer < 6) return refuse("/pitch/notes", "notes needs capabilitiesVersion 6");
      else if (m.key == "notes") notes = &m.value;
      else return refuse("/pitch/" + json::pointerToken(m.key), "unknown key '" + m.key + "'");
    }
    if (version->integer < 6 && (!units || !range)) return refuse("/pitch", "pitch needs units and range before capabilitiesVersion 6");
    Tunable pitch;
    pitch.anyUnit = !units;
    if (units && units->type != Value::Type::Array)
      return refuse("/pitch/units", "units must be an array of \"p/q octave\" strings");
    for (std::size_t i = 0; units && i < units->items.size(); ++i) {
      const Value& item = units->items[i];
      const auto unit = item.type == Value::Type::String ? detail::parseUnit(item.text) : std::nullopt;
      if (!unit)
        return refuse("/pitch/units/" + std::to_string(i), "a unit is a string \"p/q octave\"");
      pitch.units.push_back(*unit);
    }
    pitch.low = std::numeric_limits<std::int64_t>::min();
    pitch.high = std::numeric_limits<std::int64_t>::max();
    if (range) {
      const std::vector<Value>& ends = range->items;
      if (range->type != Value::Type::Array || ends.size() != 2 ||
          ends[0].type != Value::Type::Integer || ends[1].type != Value::Type::Integer ||
          ends[0].integer > 0 || ends[1].integer < 0)
        return refuse("/pitch/range", "range must be two integers, the first 0 or less and the second 0 or more");
      pitch.low = ends[0].integer;
      pitch.high = ends[1].integer;
    }
    if (notes) {
      std::vector<std::int32_t> ends;
      if (notes->type != Value::Type::Array || notes->items.size() != 2)
        return refuse("/pitch/notes", "notes must be two names of notes, the lowest and the highest");
      for (std::size_t i = 0; i < 2; ++i) {
        const Value& item = notes->items[i];
        const auto note = item.type == Value::Type::String ? detail::parseNote(item.text) : std::nullopt;
        if (!note) return refuse("/pitch/notes/" + std::to_string(i), "a note is a string from \"C0\" to \"B9\", such as \"C#3\"");
        ends.push_back(*note);
      }
      if (ends[0] > ends[1]) return refuse("/pitch/notes", "the first note must be no higher than the second");
      pitch.notes = std::pair(ends[0], ends[1]);
    }
    caps.pitch = std::move(pitch);
  }
  if (const Value* a = find("arrangement")) {
    if (a->type != Value::Type::Bool) return refuse("/arrangement", "arrangement must be a boolean");
    caps.arrangement = a->boolean;
  }
  for (const auto& [key, has] : {std::pair("lengths", &caps.lengths), std::pair("dynamics", &caps.dynamics),
                                std::pair("movingKeep", &caps.movingKeep), std::pair("grid", &caps.grid)})
    if (const Value* a = find(key)) {
      if (a->type != Value::Type::Bool) return refuse("/" + std::string(key), std::string(key) + " must be a boolean");
      *has = a->boolean;
    }
  // The list `key`, if it is there, of different names among `known`; what is wrong, if anything is.
  const auto namesAmong = [&](const char* key, const auto& known, const char* what,
                              std::set<std::string>& out) -> std::optional<Error> {
    const Value* v = find(key);
    if (!v) return std::nullopt;
    const std::string at = "/" + std::string(key);
    if (v->type != Value::Type::Array)
      return refuse(at, std::string(key) + " must be an array of " + what + "s");
    for (std::size_t i = 0; i < v->items.size(); ++i) {
      const Value& item = v->items[i];
      const std::string ptr = at + "/" + std::to_string(i);
      if (item.type != Value::Type::String || std::find(known.begin(), known.end(), item.text) == known.end())
        return refuse(ptr, std::string("not a ") + what + " an engine can perform");
      if (!out.insert(item.text).second) return refuse(ptr, "'" + item.text + "' is listed twice");
    }
    return std::nullopt;
  };
  if (auto e = namesAmong("processes", detail::kProcessNames, "process type", caps.processes)) return *std::move(e);
  if (auto e = namesAmong("laws", detail::kLawNames, "kind of law", caps.laws)) return *std::move(e);
  if (version->integer < 6)
    for (const char* kind : {"length", "dynamic"})
      if (caps.laws.count(kind)) return refuse("/laws", std::string("a law of the kind '") + kind + "' needs capabilitiesVersion 6");
  const std::pair<const char*, std::optional<std::int64_t>*> limits[] = {
      {"maxLanes", &caps.maxLanes},
      {"maxPeriod", &caps.maxPeriod},
      {"maxPassages", &caps.maxPassages},
      {"maxEntries", &caps.maxEntries}};
  for (const auto& [key, limit] : limits) {
    const Value* v = find(key);
    if (!v) continue;
    if (v->type != Value::Type::Integer || v->integer < 1)
      return refuse("/" + std::string(key), std::string(key) + " must be a positive integer");
    *limit = v->integer;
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
