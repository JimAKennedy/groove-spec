// SPDX-License-Identifier: Apache-2.0
#include "needs.h"

#include <algorithm>
#include <cstdint>
#include <utility>
#include <variant>
#include <vector>

namespace groovespec::command {
namespace {

const Lane& laneOf(const Missing& m, const std::vector<Lane>& lanes) {
  return *std::find_if(lanes.begin(), lanes.end(), [&](const Lane& lane) { return lane.name == m.lane; });
}

// Widens `engine`'s notes until they hold every step of `lane`, which has an origin, or reach the
// last note that has a name.
void widen(Capabilities& engine, const Lane& lane) {
  constexpr std::int32_t kLowest = -48, kHighest = 71;  // C0 and B9
  Document one;  // which plays nothing but that lane
  one.lanes = {lane};
  one.plays.push_back(Play{0, lane.name, Pattern::residue(1, {0}), {}});
  for (;;) {
    const auto checked = check(one, engine);
    const auto* missing = std::get_if<std::vector<Missing>>(&checked);
    auto& notes = *engine.pitch->notes;
    bool wider = false;
    for (const Missing& m : missing ? *missing : std::vector<Missing>{}) {
      if (m.unsupported != "pitch-range") continue;
      // An end of the range that the notes do not reach: the low one is below its limit.
      if (m.needs < m.limit ? notes.first == kLowest : notes.second == kHighest) continue;
      m.needs < m.limit ? --notes.first : ++notes.second;
      wider = true;
    }
    if (!wider) return;
  }
}

// Adds what `m` says is missing.
void grant(Capabilities& engine, const Missing& m, const std::vector<Lane>& lanes) {
  if (m.unsupported == "operator") engine.operators.insert(m.name);
  if (m.unsupported == "process") engine.processes.insert(m.name);
  if (m.unsupported == "law") engine.laws.insert(m.name);
  if (m.unsupported == "accent") engine.accent = true;
  if (m.unsupported == "lengths") engine.lengths = true;
  if (m.unsupported == "dynamics") engine.dynamics = true;
  if (m.unsupported == "moving-keep") engine.movingKeep = true;
  if (m.unsupported == "grid") engine.grid = true;
  if (m.unsupported == "arrangement") engine.arrangement = true;
  if (m.unsupported == "accent-levels") engine.accentLevels = std::max(engine.accentLevels, m.needs);
  if (m.unsupported == "voices") engine.maxVoices = std::max(engine.maxVoices, m.needs);
  if ((m.unsupported == "pitch" || m.unsupported == "pitch-origin") && !engine.pitch) engine.pitch.emplace();
  if (m.unsupported == "pitch-origin") {
    const std::int32_t origin = *laneOf(m, lanes).tuning->origin;
    auto& notes = engine.pitch->notes;
    notes = notes ? std::pair(std::min(notes->first, origin), std::max(notes->second, origin)) : std::pair(origin, origin);
  }
  if (m.unsupported == "pitch-unit") {
    const Pulse unit = laneOf(m, lanes).tuning->unit;
    std::vector<Pulse>& units = engine.pitch->units;
    if (std::find(units.begin(), units.end(), unit) == units.end()) units.push_back(unit);
  }
  if (m.unsupported == "pitch-range" && laneOf(m, lanes).tuning->origin) {
    widen(engine, laneOf(m, lanes));
  } else if (m.unsupported == "pitch-range") {
    engine.pitch->low = std::min(engine.pitch->low, m.needs);
    engine.pitch->high = std::max(engine.pitch->high, m.needs);
  }
  if (m.unsupported == "lanes") engine.maxLanes = std::max(*engine.maxLanes, m.needs);
  if (m.unsupported == "period") engine.maxPeriod = std::max(*engine.maxPeriod, m.needs);
  if (m.unsupported == "changes") engine.maxChanges = std::max(engine.maxChanges, m.needs);
  if (m.unsupported == "passages") engine.maxPassages = std::max(*engine.maxPassages, m.needs);
  if (m.unsupported == "entries") engine.maxEntries = std::max(*engine.maxEntries, m.needs);
  if (m.unsupported == "pulse")
    for (const Lane& lane : lanes)
      if (lane.name == m.lane &&
          std::find(engine.pulses->begin(), engine.pulses->end(), lane.pulse) == engine.pulses->end())
        engine.pulses->push_back(lane.pulse);
}

}  // namespace

Capabilities needsOf(const Document& document) {
  Capabilities engine;
  engine.accent = false;
  engine.maxLanes = engine.maxPeriod = engine.maxPassages = engine.maxEntries = 1;
  engine.pulses.emplace();
  // An engine is not told how many levels it lacks until it has accents, nor how many
  // entries until it has arrangements, so once is not enough.
  std::vector<Missing> last;
  for (;;) {
    const auto checked = check(document, engine);
    const auto* missing = std::get_if<std::vector<Missing>>(&checked);
    // The same again is a lane that goes beyond every note that has a name.
    if (!missing || missing->empty() || *missing == last) return engine;
    last = *missing;
    for (const Missing& m : *missing) grant(engine, m, document.lanes);
  }
}

}  // namespace groovespec::command
