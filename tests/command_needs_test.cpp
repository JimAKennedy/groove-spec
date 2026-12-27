// SPDX-License-Identifier: Apache-2.0
//
// `groovespec needs`: a declaration that is enough to play a spec, and no more than enough.
#include <gtest/gtest.h>

#include <groovespec/capabilities.h>
#include <groovespec/document.h>

#include <algorithm>
#include <fstream>
#include <functional>
#include <map>
#include <sstream>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "cases.h"
#include "command.h"

namespace {

using groovespec::Capabilities;
using groovespec::Document;
using groovespec::Missing;

// How much of `document` an engine lacks.
std::size_t lacks(const Document& document, const Capabilities& engine) {
  return std::get<std::vector<Missing>>(groovespec::check(document, engine)).size();
}

// Every declaration that is `engine` with one thing less.
std::vector<std::pair<std::string, Capabilities>> withLess(const Capabilities& engine) {
  std::vector<std::pair<std::string, Capabilities>> less;
  const auto add = [&](const std::string& what, const std::function<void(Capabilities&)>& take) {
    less.emplace_back(what, engine);
    take(less.back().second);
  };
  for (const std::string& op : engine.operators)
    add(op, [&](Capabilities& c) { c.operators.erase(op); });
  for (const std::string& kind : engine.laws)
    add("the law " + kind, [&](Capabilities& c) { c.laws.erase(kind); });
  for (const std::string& type : engine.processes)
    add(type, [&](Capabilities& c) { c.processes.erase(type); });
  for (std::size_t i = 0; i < engine.pulses->size(); ++i)
    add("a pulse", [&](Capabilities& c) {
      c.pulses->erase(c.pulses->begin() + static_cast<std::ptrdiff_t>(i));
    });
  if (engine.accent) add("accent", [](Capabilities& c) { c.accent = false; });
  if (engine.arrangement) add("arrangement", [](Capabilities& c) { c.arrangement = false; });
  if (engine.lengths) add("lengths", [](Capabilities& c) { c.lengths = false; });
  if (engine.dynamics) add("dynamics", [](Capabilities& c) { c.dynamics = false; });
  if (engine.movingKeep) add("movingKeep", [](Capabilities& c) { c.movingKeep = false; });
  if (engine.grid) add("grid", [](Capabilities& c) { c.grid = false; });
  if (engine.accentLevels > 1) add("accentLevels", [](Capabilities& c) { --c.accentLevels; });
  if (*engine.maxLanes > 1) add("maxLanes", [](Capabilities& c) { --*c.maxLanes; });
  if (*engine.maxPeriod > 1) add("maxPeriod", [](Capabilities& c) { --*c.maxPeriod; });
  if (engine.maxPassages && *engine.maxPassages > 1)
    add("maxPassages", [](Capabilities& c) { --*c.maxPassages; });
  if (engine.maxEntries && *engine.maxEntries > 1)
    add("maxEntries", [](Capabilities& c) { --*c.maxEntries; });
  if (engine.maxVoices > 1) add("maxVoices", [](Capabilities& c) { --c.maxVoices; });
  if (engine.pitch) {
    add("pitch", [](Capabilities& c) { c.pitch.reset(); });
    for (std::size_t i = 0; i < engine.pitch->units.size(); ++i)
      add("a unit", [&](Capabilities& c) {
        c.pitch->units.erase(c.pitch->units.begin() + static_cast<std::ptrdiff_t>(i));
      });
    if (engine.pitch->notes) {
      add("notes", [](Capabilities& c) { c.pitch->notes.reset(); });
      if (engine.pitch->notes->first < engine.pitch->notes->second) {
        add("its lowest note", [](Capabilities& c) { ++c.pitch->notes->first; });
        add("its highest note", [](Capabilities& c) { --c.pitch->notes->second; });
      }
    }
    if (engine.pitch->low < 0) add("a low step", [](Capabilities& c) { ++c.pitch->low; });
    if (engine.pitch->high > 0) add("a high step", [](Capabilities& c) { --c.pitch->high; });
  }
  return less;
}

TEST(CommandNeeds, IsEnoughAndNoMoreThanEnough) {
  const auto cases = groovespec::testing::performingCases();
  ASSERT_GT(cases.size(), 100u);
  std::size_t tried = 0, beyond = 0;
  for (const auto& c : cases) {
    std::istringstream in(c.text);
    std::ostringstream out, err;
    ASSERT_EQ(groovespec::command::run({"needs", "-"}, in, out, err), 0) << c.name << err.str();
    const auto read = groovespec::readCapabilities(out.str());
    const auto* engine = std::get_if<Capabilities>(&read);
    ASSERT_TRUE(engine) << c.name << ": " << out.str();
    ASSERT_TRUE(engine->maxLanes && engine->maxPeriod && engine->pulses) << out.str();
    const Document document = std::get<Document>(groovespec::read(c.text));
    // A lane that goes beyond the last note that has a name is more than any declaration holds.
    if (lacks(document, *engine) != 0 && engine->pitch && engine->pitch->notes &&
        (engine->pitch->notes->first == -48 || engine->pitch->notes->second == 71)) {
      const auto missing = groovespec::check(document, *engine);
      for (const Missing& m : std::get<std::vector<Missing>>(missing))
        EXPECT_EQ(m.unsupported, "pitch-range") << c.name;
      ++beyond;
      continue;
    }
    EXPECT_EQ(lacks(document, *engine), 0u) << c.name << ": " << out.str();
    for (const auto& [what, less] : withLess(*engine)) {
      ++tried;
      EXPECT_GT(lacks(document, less), 0u) << c.name << " does not need " << what;
    }
  }
  EXPECT_GT(tried, 1000u);
  EXPECT_GT(beyond, 0u);
}

// tests/fixtures/needs.txt holds what the command wrote for every case that performed before
// version 4 of the language: a name, a tab, and the declaration on one line.
TEST(CommandNeeds, AsksOfADrumSpecWhatItAlwaysDid) {
  std::map<std::string, std::string> texts;
  for (const auto& c : groovespec::testing::performingCases()) texts.emplace(c.name, c.text);
  std::ifstream recorded(std::string(GROOVESPEC_SOURCE_DIR) + "/tests/fixtures/needs.txt");
  std::size_t compared = 0;
  for (std::string line; std::getline(recorded, line);) {
    if (line.empty() || line[0] == '#') continue;
    const std::string name = line.substr(0, line.find('\t'));
    const auto text = texts.find(name);
    if (text == texts.end()) {
      ADD_FAILURE() << name << " no longer performs, or is gone";
      continue;
    }
    std::istringstream in(text->second);
    std::ostringstream out, err;
    ASSERT_EQ(groovespec::command::run({"needs", "-"}, in, out, err), 0) << name << err.str();
    std::string declaration = out.str();
    declaration.erase(std::remove(declaration.begin(), declaration.end(), '\n'), declaration.end());
    EXPECT_EQ(declaration, line.substr(name.size() + 1)) << name;
    ++compared;
  }
  EXPECT_GT(compared, 300u);
}

TEST(CommandNeeds, WritesADeclaration) {
  std::istringstream in(R"({"schemaVersion": 3, "meter": "4/4",
    "ensemble": {"lanes": {"kick": {"pulse": "1/16"}, "hat": {"pulse": "1/8"}}},
    "passages": {
      "A": {"statements": [{"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}]},
      "B": {"statements": [
        {"play": {"lane": "kick", "pattern": {"euclid": [5, 16]},
                  "accent": [{"meter": "bar"}, {"meter": "beat"}]}},
        {"play": {"lane": "hat", "pattern": {"rotate": [{"euclid": [3, 8]}, 1]}}},
        {"process": {"type": "break", "lanes": ["hat"], "every": {"bars": 4},
                     "length": {"bars": 1}}}]}},
    "arrangement": [{"passage": "A", "bars": 4}, {"passage": "B", "bars": 4},
                    {"passage": "A", "bars": 4}]})");
  std::ostringstream out, err;
  EXPECT_EQ(groovespec::command::run({"needs", "-"}, in, out, err), 0);
  EXPECT_EQ(err.str(), "");
  EXPECT_EQ(out.str(), R"({"capabilitiesVersion": 3,
 "operators": ["euclid", "rotate"],
 "accent": true,
 "accentLevels": 2,
 "processes": ["break"],
 "maxLanes": 2,
 "maxPeriod": 16,
 "pulses": ["1/16", "1/8"],
 "arrangement": true,
 "maxPassages": 2,
 "maxEntries": 3}
)");
}

TEST(CommandNeeds, AsksForTheNotesOfALaneThatPlaysThem) {
  std::istringstream in(R"({"schemaVersion": 6,
    "ensemble": {"lanes": {"cello": {"pulse": "1/16", "pitch": {"unit": "1/24 octave", "origin": "C3", "range": [-23, 24]}},
                           "bell": {"pulse": "1/16", "pitch": {"unit": "1/12 octave", "origin": "C5", "range": [0, 7]}}}},
    "statements": [{"play": {"lane": "cello", "pattern": {"euclid": [5, 16]}}},
                   {"play": {"lane": "bell", "pattern": {"euclid": [1, 16]}}}]})");
  std::ostringstream out, err;
  EXPECT_EQ(groovespec::command::run({"needs", "-"}, in, out, err), 0);
  EXPECT_EQ(out.str(), R"({"capabilitiesVersion": 6,
 "operators": ["euclid"],
 "accent": false,
 "processes": [],
 "pitch": {"units": ["1/24 octave", "1/12 octave"], "range": [0, 0], "notes": ["C2", "G5"]},
 "maxLanes": 2,
 "maxPeriod": 16,
 "pulses": ["1/16"],
 "arrangement": false}
)");
}

TEST(CommandNeeds, ARefusedSpecNeedsNothing) {
  std::istringstream in("{\"schemaVersion\": 1}");
  std::ostringstream out, err;
  EXPECT_EQ(groovespec::command::run({"needs", "-"}, in, out, err), 1);
  EXPECT_EQ(out.str(), "");
  EXPECT_EQ(err.str().rfind("<stdin>:1:1: ", 0), 0u) << err.str();
}

}  // namespace
