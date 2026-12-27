// SPDX-License-Identifier: Apache-2.0
#include "needs.h"

#include <algorithm>
#include <variant>
#include <vector>

namespace groovespec::command {
namespace {

// Adds what `m` says is missing.
void grant(Capabilities& engine, const Missing& m, const std::vector<Lane>& lanes) {
  if (m.unsupported == "operator") engine.operators.insert(m.name);
  if (m.unsupported == "process") engine.processes.insert(m.name);
  if (m.unsupported == "law") engine.laws.insert(m.name);
  if (m.unsupported == "accent") engine.accent = true;
  if (m.unsupported == "arrangement") engine.arrangement = true;
  if (m.unsupported == "accent-levels") engine.accentLevels = std::max(engine.accentLevels, m.needs);
  if (m.unsupported == "voices") engine.maxVoices = std::max(engine.maxVoices, m.needs);
  if (m.unsupported == "pitch") engine.pitch.emplace();
  if (m.unsupported == "pitch-unit")
    for (const Lane& lane : lanes)
      if (lane.name == m.lane &&
          std::find(engine.pitch->units.begin(), engine.pitch->units.end(), lane.tuning->unit) == engine.pitch->units.end())
        engine.pitch->units.push_back(lane.tuning->unit);
  if (m.unsupported == "pitch-range") {
    engine.pitch->low = std::min(engine.pitch->low, m.needs);
    engine.pitch->high = std::max(engine.pitch->high, m.needs);
  }
  if (m.unsupported == "lanes") engine.maxLanes = std::max(*engine.maxLanes, m.needs);
  if (m.unsupported == "period") engine.maxPeriod = std::max(*engine.maxPeriod, m.needs);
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
  for (;;) {
    const auto checked = check(document, engine);
    const auto* missing = std::get_if<std::vector<Missing>>(&checked);
    if (!missing || missing->empty()) return engine;
    for (const Missing& m : *missing) grant(engine, m, document.lanes);
  }
}

}  // namespace groovespec::command
