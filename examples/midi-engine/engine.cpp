// SPDX-License-Identifier: Apache-2.0
#include "engine.h"

#include <groovespec/capabilities.h>

#include <algorithm>
#include <map>
#include <numeric>
#include <tuple>
#include <utility>

namespace midi_engine {

using groovespec::PerformedLane;
using groovespec::Performance;
using groovespec::PlacedPassage;
using groovespec::Time;

// region:declare
std::string_view declaration() {
  return R"({"capabilitiesVersion": 7,
 "operators": ["euclid", "residue", "cells", "fixed", "union", "intersect",
               "complement", "rotate", "ref", "moduli"],
 "accent": true,
 "accentLevels": 3,
 "processes": ["break", "construction", "reduction", "phase-shift-lock"],
 "laws": ["keep", "voice", "pitch", "length", "dynamic"],
 "maxVoices": 16,
 "pitch": {"range": [-48, 48], "notes": ["C0", "G9"]},
 "lengths": true,
 "dynamics": true,
 "maxChanges": 64,
 "movingKeep": true,
 "grid": true,
 "maxLanes": 16,
 "maxPeriod": 4096,
 "arrangement": true,
 "maxPassages": 64,
 "maxEntries": 1024}
)";
}
// endregion:declare

namespace {

// What a declaration has no words for.
constexpr std::int64_t kLongest = 65536;                     // whole notes in a song
constexpr std::int64_t kFinest = std::int64_t{1} << 31;      // parts of a whole note
constexpr std::int64_t kMostPulses = std::int64_t{1} << 20;  // of a lane in one entry

Refused tooMuch(const std::string& what) {
  return Refused{false, {{"this engine cannot play it: " + what}}};
}

// Times below stay within 64 bits: a time is less than kLongest * kFinest parts, which is
// 2^47, and a tick is found from it times twice kTicksPerWhole, which is less than 2^13.
std::int64_t nearestTick(std::int64_t num, std::int64_t den) {
  return (num * kTicksPerWhole * 2 + den) / (den * 2);
}

std::int64_t divideUp(std::int64_t a, std::int64_t b) { return (a + b - 1) / b; }

bool longerThan(Time time, std::int64_t wholeNotes) {
  return time.num / time.den >= wholeNotes && time != Time{wholeNotes, 1};
}

// How many parts of a whole note both are whole numbers of, unless that is too many.
std::optional<std::int64_t> partsOf(std::int64_t a, std::int64_t b) {
  if (a > kFinest || b > kFinest || a / std::gcd(a, b) > kFinest / b) return std::nullopt;
  return std::lcm(a, b);
}

Refused tooFine() {
  return tooMuch("its times are finer than 1/" + std::to_string(kFinest) + " of a whole note");
}

// Lays the lanes of one entry out in time, from `start` on. What `entry` holds is in `song` already, and stays there.
std::optional<Refused> addLines(Song& song, const std::vector<PerformedLane>& lanes,
                                const PlacedPassage& entry, Time start) {
  const Time length = entry.length;
  const Refused tooLong =
      tooMuch("it is longer than " + std::to_string(kLongest) + " whole notes");
  if (longerThan(start, kLongest) || longerThan(length, kLongest)) return tooLong;
  const auto both = partsOf(start.den, length.den);
  if (!both) return tooFine();
  const std::int64_t end = start.num * (*both / start.den) + length.num * (*both / length.den);
  if (end > kLongest * *both) return tooLong;
  song.ticks = nearestTick(end, *both);
  for (const PerformedLane& lane : lanes) {
    const auto shared = partsOf(*both, lane.pulse.den);
    if (!shared) return tooFine();
    const std::int64_t parts = *shared;
    const std::int64_t lasts = length.num * (parts / length.den);
    // A pulse that is longer than the entry plays once, at its start.
    const std::int64_t step =
        std::min(lane.pulse.num, kLongest * lane.pulse.den) * (parts / lane.pulse.den);
    const std::int64_t pulses = divideUp(lasts, step);
    if (pulses > kMostPulses)
      return tooMuch("lane '" + lane.name + "' has more than " + std::to_string(kMostPulses) +
                     " pulses in one entry");
    std::size_t track = 0;
    while (track < song.tracks.size() && song.tracks[track].name != lane.name) ++track;
    if (track == song.tracks.size()) song.tracks.push_back(Track{lane.name, lane.stratum, {}});
    // One entry may choose where another does not.
    if (!lane.voices.empty()) song.tracks[track].voices = lane.voices;
    if (lane.unit) song.tracks[track].unit = lane.unit;
    if (lane.origin) song.tracks[track].origin = lane.origin;
    song.lines.push_back(
        Line{&lane, track, start.num * (parts / start.den), step, parts, pulses, entry.playing, groovespec::lawOf(entry, lane.name)});
  }
  return std::nullopt;
}

// Whether MIDI can write a bar of this meter.
bool writable(const std::optional<groovespec::EvaluatedMeter>& meter) {
  return meter && meter->pulse.num == 1 && (meter->pulse.den & (meter->pulse.den - 1)) == 0 && meter->pulse.den <= 128 &&
         meter->bar <= 255;
}

// From `tick` on the bars have so many beats, unless they have already.
void sign(Song& song, std::int64_t tick, std::int64_t beats, std::int64_t unit) {
  const Signature s{tick, static_cast<int>(beats), static_cast<int>(unit)};
  if (song.signatures.empty() || song.signatures.back().beats != s.beats || song.signatures.back().unit != s.unit)
    song.signatures.push_back(s);
}

// The bars of one entry, from `start` on, where MIDI can write its meter: whole ones, and for what is left one of its own.
// Gives when that ends, which is when the entry does or, where no bar of MIDI's is that long, after a rest.
std::optional<Time> addBars(Song& song, const std::optional<groovespec::EvaluatedMeter>& meter, Time start,
                            const PlacedPassage& entry, std::size_t number) {
  constexpr std::int64_t kMostBeats = 255, kFinestUnit = 64;  // a DAW may offer nothing finer
  const Time length = entry.length;
  const auto after = [&](std::int64_t num, std::int64_t den) -> std::optional<Time> {
    const auto parts = partsOf(start.den, den);
    if (!parts) return std::nullopt;
    const std::int64_t sum = start.num * (*parts / start.den) + num * (*parts / den), g = std::gcd(sum, *parts);
    return Time{sum / g, *parts / g};
  };
  if (!writable(meter)) return after(length.num, length.den);
  const std::int64_t unit = meter->pulse.den, bar = meter->bar;
  const std::int64_t tick = nearestTick(start.num, start.den);
  // The entry is no longer than kLongest, so all of this stays within 64 bits.
  const std::int64_t whole = length.num * unit / (length.den * bar);
  if (whole > 0) sign(song, tick, bar, unit);
  const std::int64_t left = length.num * unit - whole * bar * length.den;  // in parts of length.den * unit
  if (left == 0) return after(length.num, length.den);
  std::int64_t beats = 0, of = 0;
  for (std::int64_t each = unit; each == unit || each <= kFinestUnit; each *= 2) {
    const std::int64_t count = divideUp(left * (each / unit), length.den);
    if (count <= kMostBeats && (of == 0 || count * of < beats * each)) beats = count, of = each;
  }
  sign(song, tick + whole * bar * (kTicksPerWhole / unit), beats, of);
  const std::int64_t rest = beats * length.den - left * (of / unit);
  if (rest == 0) return after(length.num, length.den);
  const std::int64_t restParts = length.den * of, g = std::gcd(rest, restParts);
  song.rests.push_back(Rest{number, entry.passage, static_cast<int>(beats), static_cast<int>(of), Time{rest / g, restParts / g}});
  return after(whole * bar * (of / unit) + beats, of);
}

}  // namespace

std::int64_t Line::tickOf(std::int64_t pulse) const {
  return nearestTick(start + pulse * step, parts);
}

int velocityOf(std::int32_t level, std::optional<groovespec::Dynamic> dynamic) {
  // The declaration says 3 levels. No accent is first, and then the strongest.
  if (!dynamic) {
    constexpr int kVelocities[] = {72, 120, 104, 88};
    return kVelocities[level];
  }
  constexpr int kMarks[] = {16, 30, 44, 58, 72, 86, 99, 112};  // from ppp to fff
  constexpr int kAccents[] = {0, 15, 10, 5};                   // which leaves room above fff
  return kMarks[static_cast<int>(*dynamic)] + kAccents[level];
}

std::int64_t ticksOf(const PerformedLane& lane, std::optional<groovespec::Pulse> length) {
  if (!length && !lane.origin) return 0;
  // A lane of notes that does not say how long they last holds each for a pulse.
  std::int64_t num = length ? length->num : lane.pulse.num, den = length ? length->den : lane.pulse.den;
  if (num / den >= kLongest) return kLongest * kTicksPerWhole;
  const std::int64_t whole = num / den;
  num %= den;
  // Its parts can be anything within 64 bits. Those that are too fine to matter are dropped.
  while (den > kFinest) num /= 2, den /= 2;
  return std::max<std::int64_t>(whole * kTicksPerWhole + nearestTick(num, den), 1);
}

std::variant<Song, Refused> load(std::string_view json, const std::optional<Length>& length,
                                  std::optional<std::int64_t> seed) {
  // region:read
  // The declaration is the engine's own, so it always reads.
  static const auto kCapabilities =
      std::get<groovespec::Capabilities>(groovespec::readCapabilities(declaration()));

  auto result = groovespec::perform(json, kCapabilities, {}, seed);
  if (const auto* refusals = std::get_if<std::vector<groovespec::Refusal>>(&result)) {
    Refused refused;
    for (const groovespec::Refusal& r : *refusals) {
      // What this engine lacks has no place in the text; what is wrong with the spec has.
      const std::string place =
          r.line == 0 ? "" : std::to_string(r.line) + ":" + std::to_string(r.column);
      refused.reasons.push_back({r.reason, place});
    }
    return refused;
  }
  // endregion:read
  Song song;
  song.performance = std::get<Performance>(std::move(result));
  const Performance& p = song.performance;

  if (p.arrangement.empty()) {
    // It loops for ever, so somebody has to say when to stop.
    const Length asked = length.value_or(Length{});
    if (asked.in == Length::In::Bars && !p.meter)
      return Refused{true, {{"the spec has no meter, so it has no bars; use --whole-notes"}}};
    Time end{asked.count, 1};
    if (p.meter && asked.in != Length::In::WholeNotes) {
      const std::int64_t bar = p.meter->bar, num = p.meter->pulse.num;
      if (asked.count > kLongest || num > kLongest || bar > kFinest)
        return tooMuch("its bars are too long");
      end = Time{asked.count * num * bar, p.meter->pulse.den};
      const std::int64_t g = std::gcd(end.num, end.den);
      end = Time{end.num / g, end.den / g};
    }
    const PlacedPassage once{"", Time{0, 1}, end};
    if (auto refused = addLines(song, p.lanes, once, once.start)) return std::move(*refused);
    if (writable(p.meter)) sign(song, 0, p.meter->bar, p.meter->pulse.den);
    return song;
  }
  if (length) return Refused{true, {{"the spec has an arrangement, and so its own length"}}};
  std::map<std::string, std::size_t> all, soFar;  // how often each passage plays
  for (const PlacedPassage& entry : p.arrangement) ++all[entry.passage];
  Time at{0, 1};  // when the entry starts, which is later than the spec has it after a rest
  for (const PlacedPassage& entry : p.arrangement) {
    const auto passage = std::find_if(p.passages.begin(), p.passages.end(),
                                      [&](const auto& each) { return each.name == entry.passage; });
    if (auto refused = addLines(song, passage->lanes, entry, at)) return std::move(*refused);
    song.sections.push_back(Section{nearestTick(at.num, at.den), entry.passage, ++soFar[entry.passage], all[entry.passage]});
    const auto next = addBars(song, passage->meter, at, entry, song.sections.size());
    if (!next) return tooFine();
    at = *next;
  }
  song.silence = nearestTick(at.num, at.den) - song.ticks;
  return song;
}

// region:ahead
std::variant<std::vector<Note>, Refused> playAhead(const Song& song) {
  std::vector<Note> notes;
  for (const Line& line : song.lines) {
    // For `pulses` pulses from the line's start. An entry's length is a whole number of them;
    // one that was cut from a loop ends at the first pulse that is too late.
    const auto time = [&](std::int64_t num) {
      const std::int64_t g = std::gcd(num, line.parts);
      return Time{num / g, line.parts / g};
    };
    PlacedPassage entry{"", time(line.start), time(line.pulses * line.step), line.playing};
    if (line.law) entry.laws.push_back({line.lane->name, *line.law});
    const auto hits = groovespec::hitsOf(entry, *line.lane);
    if (const auto* error = std::get_if<groovespec::Error>(&hits))
      return Refused{false, {{error->message}}};
    for (const groovespec::TimedHit& hit : std::get<std::vector<groovespec::TimedHit>>(hits))
      notes.push_back(noteOf(nearestTick(hit.at.num, hit.at.den), line, hit));
  }
  std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) {
    return std::tie(a.tick, a.track) < std::tie(b.tick, b.track);
  });
  return notes;
}
// endregion:ahead

Player::Player(const Song& song) {
  playing_.reserve(song.lines.size());
  for (const Line& line : song.lines) playing_.push_back(Playing{&line, 0});
}

}  // namespace midi_engine
