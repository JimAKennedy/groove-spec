// SPDX-License-Identifier: Apache-2.0
//
// Runs every conformance case in conformance/ (format: conformance/README.md).
// The shape of a case is checked by schema/case.schema.json under the `schema`
// token; this runner checks only what the schema cannot see.
#include <gtest/gtest.h>

#include <groovespec/capabilities.h>
#include <groovespec/perform.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <exception>
#include <stdexcept>
#include <string>
#include <tuple>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include "cases.h"
#include "json.h"

namespace {

namespace json = groovespec::json;
using groovespec::Capabilities;
using groovespec::Error;
using groovespec::Performance;
using groovespec::PerformedLane;
using groovespec::Refusal;
using groovespec::testing::CaseFileError;
using groovespec::testing::member;
using groovespec::testing::toText;
using groovespec::testing::writeString;

std::size_t casesRaised = 0;  // how many were performed again at version 9

std::filesystem::path conformanceDir() {
  return std::filesystem::path(GROOVESPEC_SOURCE_DIR) / "conformance";
}

// Every entry under conformance/, at any depth, sorted: files, directories, symlinks
// (not followed), and anything else.
std::vector<std::filesystem::path> allEntries() {
  std::vector<std::filesystem::path> entries;
  const std::filesystem::path dir = conformanceDir();
  if (!std::filesystem::is_directory(dir)) {
    return entries;
  }
  // The default options do not follow a symlink to a directory.
  for (const auto& entry : std::filesystem::recursive_directory_iterator(dir)) {
    entries.push_back(entry.path());
  }
  std::sort(entries.begin(), entries.end());
  return entries;
}

// A regular file itself, not a link to one.
bool isPlainFile(const std::filesystem::path& p) {
  return std::filesystem::symlink_status(p).type() == std::filesystem::file_type::regular;
}

// A case file: a plain lower-case `.json` file directly in conformance/.
bool isCaseFile(const std::filesystem::path& p) {
  return isPlainFile(p) && p.parent_path() == conformanceDir() && p.extension() == ".json";
}

bool isReadme(const std::filesystem::path& p) {
  return isPlainFile(p) && p.parent_path() == conformanceDir() && p.filename() == "README.md";
}

// The case files, sorted.
std::vector<std::filesystem::path> caseFiles() {
  std::vector<std::filesystem::path> files;
  for (const auto& p : allEntries()) {
    if (isCaseFile(p)) {
      files.push_back(p);
    }
  }
  return files;
}

// Entries that are neither a case nor the top-level README.md (a subdirectory, a
// file in one, a link, a fifo, ...), named relative to conformance/.
std::vector<std::string> strayFiles() {
  std::vector<std::string> stray;
  for (const auto& p : allEntries()) {
    if (!isCaseFile(p) && !isReadme(p)) {
      stray.push_back(p.lexically_relative(conformanceDir()).generic_string());
    }
  }
  return stray;
}

std::string fromHex(std::string_view hex) {
  if (hex.size() % 2 != 0) {
    throw CaseFileError("`documentHex` has an odd length");
  }
  const auto digit = [](char c) -> int {
    if (c >= '0' && c <= '9') {
      return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
      return c - 'a' + 10;
    }
    throw CaseFileError("`documentHex` holds a character outside 0-9a-f");
  };
  std::string bytes;
  for (std::size_t i = 0; i < hex.size(); i += 2) {
    bytes += static_cast<char>(digit(hex[i]) * 16 + digit(hex[i + 1]));
  }
  return bytes;
}

// A member the case file must have, of the given type; else a case-file error.
const json::Value& required(const json::Value& object, std::string_view key,
                            json::Value::Type type) {
  const json::Value* v = member(object, key);
  if (v == nullptr) {
    throw CaseFileError("`" + std::string(key) + "` is missing");
  }
  if (v->type != type) {
    throw CaseFileError("`" + std::string(key) + "` has the wrong type");
  }
  return *v;
}

std::string showInts(const std::vector<std::int64_t>& values) {
  std::string out = "[";
  for (std::size_t i = 0; i < values.size(); ++i) {
    out += (i > 0 ? ", " : "") + std::to_string(values[i]);
  }
  return out + "]";
}

std::vector<std::int64_t> intsOf(const json::Value& v) {
  std::vector<std::int64_t> out;
  for (const auto& item : v.items) {
    out.push_back(item.integer);
  }
  return out;
}

std::string quoted(const std::string& s) {
  std::string out;
  writeString(out, s);
  return out;
}

std::string line(const std::string& file, const std::string& path, const std::string& expected,
                 const std::string& got) {
  return file + ": " + path + ": expected " + expected + ", got " + got;
}

// The lengths or the dynamics a lane lists, as they are written.
template <class T>
std::vector<std::string> textsOf(const std::vector<T>& values) {
  std::vector<std::string> out;
  for (const T& value : values) out.push_back(toString(value));
  return out;
}

std::string timeText(const groovespec::Time& t) {
  return std::to_string(t.num) + "/" + std::to_string(t.den);
}

// The strings of a list, or the integers.
std::string listed(const json::Value* given) {
  std::string out = given ? "" : "absent";
  for (std::size_t i = 0; given && i < given->items.size(); ++i) out += given->items[i].text + " ";
  return out;
}
std::string stepsOf(const json::Value* given) { return given ? showInts(intsOf(*given)) : "absent"; }

// The chance of a law with `keep`, and where it moves, what it moves to and when.
std::string keepOf(const json::Value& law) {
  std::string out = required(law, "keep", json::Value::Type::String).text;
  if (const json::Value* to = member(law, "to")) out += " to " + to->text;
  if (const json::Value* span = member(law, "span"))
    for (const json::Value& time : span->items) out += " at " + time.text;
  return out;
}
std::string keepOf(const groovespec::PerformedLaw& law) {
  const auto text = [](const groovespec::Chance& c) { return std::to_string(c.num) + "/" + std::to_string(c.den); };
  std::string out = text(law.keep);
  if (law.moving) out += " to " + text(law.moving->to) + " at " + timeText(law.moving->from) + " at " + timeText(law.moving->until);
  return out;
}

// The first of the windows `asked`, one or a list, in which `lane` does not sound as it says, asked in
// playing `own` unless a window says another, and under `law` where there is one.
std::string compareSounds(const std::string& file, const std::string& at, const json::Value& asked, const PerformedLane& lane,
                          std::int64_t own, const groovespec::PerformedLaw* law) {
  std::vector<const json::Value*> windows;
  if (asked.type == json::Value::Type::Array)
    for (const json::Value& each : asked.items) windows.push_back(&each);
  else
    windows.push_back(&asked);
  for (const json::Value* window : windows) {
    const json::Value* another = member(*window, "playing");
    const std::int64_t playing = another ? another->integer : own;
    std::vector<std::int64_t> heard, heardAt, heardSteps;
    std::string heardAs, heardLengths, heardDynamics;
    const std::int64_t to = required(*window, "to", json::Value::Type::Integer).integer;
    for (std::int64_t p = required(*window, "from", json::Value::Type::Integer).integer; p < to; ++p) {
      const auto level = groovespec::heard(lane, p, playing, law);
      if (level.has_value() != groovespec::sounds(lane, p, playing, law)) {
        return line(file, at, "sounds as heard", std::to_string(p));
      }
      if (level) {
        heard.push_back(p);
        heardAt.push_back(*level);
        const auto hit = groovespec::hitAt(lane, p, playing, law);
        if (!hit || hit->level != *level) {
          return line(file, at, "hitAt as heard", std::to_string(p));
        }
        heardSteps.push_back(hit->step);
        if (hit->length.has_value() == lane.lengths.empty() || hit->dynamic.has_value() == lane.dynamics.empty()) {
          return line(file, at, "a length and a dynamic where the lane lists them, and only there", std::to_string(p));
        }
        if (hit->length) heardLengths += toString(*hit->length) + " ";
        if (hit->dynamic) heardDynamics += toString(*hit->dynamic) + " ";
        if (!lane.voices.empty()) {
          heardAs += lane.voices.at(static_cast<std::size_t>(hit->voice)) + " ";
        }
      }
    }
    const std::vector<std::int64_t> pulses =
        intsOf(required(*window, "pulses", json::Value::Type::Array));
    if (pulses != heard) {
      return line(file, at, showInts(pulses), showInts(heard));
    }
    const json::Value* wantHeardAt = member(*window, "levels");
    if (wantHeardAt && intsOf(*wantHeardAt) != heardAt) {
      return line(file, at, showInts(intsOf(*wantHeardAt)), showInts(heardAt));
    }
    const json::Value* wantHeardAs = member(*window, "voice");
    if (wantHeardAs && listed(wantHeardAs) != heardAs) {
      return line(file, at, listed(wantHeardAs), heardAs);
    }
    for (const auto& [field, heardThese] : {std::pair("length", heardLengths), std::pair("dynamic", heardDynamics)}) {
      const json::Value* wanted = member(*window, field);
      if (wanted && listed(wanted) != heardThese) {
        return line(file, at, listed(wanted), heardThese);
      }
    }
    const json::Value* wantSteps = member(*window, "pitch");
    if (wantSteps && intsOf(*wantSteps) != heardSteps) {
      return line(file, at, stepsOf(wantSteps), showInts(heardSteps));
    }
  }
  return "";
}

// The first difference in one lane, or in a lane as it is from one of its changes on.
std::string compareLane(const std::string& file, const std::string& base, const json::Value* want, const PerformedLane* lane) {
  const auto& hits = lane->hits;
  const std::string pulse = groovespec::toString(lane->pulse);
  const json::Value* wantPulse = &required(*want, "pulse", json::Value::Type::String);
  if (wantPulse->text != pulse) {
    return line(file, base + "pulse", quoted(wantPulse->text), quoted(pulse));
  }
  std::vector<std::int64_t> accented, levels;
  for (std::size_t i = 0; i < hits.onsets.pulses.size(); ++i) {
    if (hits.levels[i] != 0) {
      accented.push_back(hits.onsets.pulses[i]);
      levels.push_back(hits.levels[i]);
    }
  }
  const json::Value* period = &required(*want, "period", json::Value::Type::Integer);
  if (period->integer != hits.onsets.period) {
    return line(file, base + "period", std::to_string(period->integer),
                std::to_string(hits.onsets.period));
  }
  const json::Value* onsets = &required(*want, "onsets", json::Value::Type::Array);
  if (intsOf(*onsets) != hits.onsets.pulses) {
    return line(file, base + "onsets", showInts(intsOf(*onsets)), showInts(hits.onsets.pulses));
  }
  const json::Value* acc = &required(*want, "accented", json::Value::Type::Array);
  if (intsOf(*acc) != accented) {
    return line(file, base + "accented", showInts(intsOf(*acc)), showInts(accented));
  }
  // A case that leaves `levels` out expects level 1 for every accented hit.
  const json::Value* wantedLevels = member(*want, "levels");
  const std::vector<std::int64_t> wantLevels =
      wantedLevels == nullptr ? std::vector<std::int64_t>(accented.size(), 1)
                              : intsOf(*wantedLevels);
  if (wantLevels != levels) {
    return line(file, base + "levels", showInts(wantLevels), showInts(levels));
  }
  // The voices of each hit, by name, or "absent" where the lane gives none.
  using Kind = groovespec::Law::Kind;
  const auto draws = [&](Kind kind) {
    return std::any_of(lane->laws.begin(), lane->laws.end(), [&](const auto& law) { return law.kind == kind; });
  };
  // Where a law draws them the hits have none.
  if ((draws(Kind::Voice) && !hits.voices.empty()) || (draws(Kind::Pitch) && !hits.steps.empty())) {
    return line(file, base + "laws", "no voices or steps where they are drawn", "some");
  }
  if ((draws(Kind::Length) && !hits.lengths.empty()) || (draws(Kind::Dynamic) && !hits.dynamics.empty())) {
    return line(file, base + "laws", "no lengths or dynamics where they are drawn", "some");
  }
  for (const auto& [field, kind, given, places] :
       {std::tuple("length", Kind::Length, textsOf(lane->lengths), hits.lengths), std::tuple("dynamic", Kind::Dynamic, textsOf(lane->dynamics), hits.dynamics)}) {
    std::string taken = given.empty() || draws(kind) ? "absent" : "";
    for (std::size_t i = 0; taken != "absent" && i < hits.onsets.pulses.size(); ++i) {
      taken += given.at(static_cast<std::size_t>(places.at(i))) + " ";
    }
    if (const std::string wanted = listed(member(*want, field)); wanted != taken) {
      return line(file, base + field, wanted, taken);
    }
  }
  const bool named = !lane->voices.empty() && !draws(Kind::Voice);
  std::string voices = named ? "" : "absent";
  for (std::size_t i = 0; named && i < hits.onsets.pulses.size(); ++i) {
    voices += lane->voices.at(static_cast<std::size_t>(hits.voices.at(i))) + " ";
  }
  if (const std::string wanted = listed(member(*want, "voice")); wanted != voices) {
    return line(file, base + "voice", wanted, voices);
  }
  // The steps of each hit and their unit, or "absent" likewise.
  const json::Value* wantUnit = member(*want, "pitchUnit");
  const std::string unit = lane->unit ? toString(*lane->unit) : "absent";
  if ((wantUnit ? wantUnit->text : "absent") != unit) {
    return line(file, base + "pitchUnit", wantUnit ? wantUnit->text : "absent", unit);
  }
  const json::Value* wantOrigin = member(*want, "origin");
  const std::string origin = lane->origin ? groovespec::noteName(*lane->origin) : "absent";
  if ((wantOrigin ? wantOrigin->text : "absent") != origin) {
    return line(file, base + "origin", wantOrigin ? wantOrigin->text : "absent", origin);
  }
  const std::string steps = lane->unit && !draws(Kind::Pitch) ? showInts(hits.steps) : "absent";
  if (const std::string wanted = stepsOf(member(*want, "pitch")); wanted != steps) {
    return line(file, base + "pitch", wanted, steps);
  }
  std::string wantLaws, laws;
  if (const json::Value* given = member(*want, "laws")) {
    for (const auto& law : given->items) {
      const json::Value* in = member(law, "in");
      std::string drawn;
      for (const char* kind : {"voice", "pitch", "length", "dynamic"}) {
        const json::Value* weights = member(law, kind);
        if (weights == nullptr) continue;
        drawn = kind;
        std::set<std::string> each;  // since their order is not part of a case
        for (const auto& w : weights->members) each.insert(" " + w.key + "=" + std::to_string(w.value.integer));
        for (const std::string& w : each) drawn += w;
      }
      if (drawn.empty()) drawn = keepOf(law);
      if (const json::Value* loop = member(law, "loop")) drawn += " loop " + std::to_string(loop->integer);
      if (const json::Value* again = member(law, "again")) drawn += " " + again->text;
      wantLaws += drawn + " in " + stepsOf(in) + " by " +
                  required(law, "key", json::Value::Type::String).text + "; ";
    }
  }
  for (const auto& law : lane->laws) {
    std::string drawn = keepOf(law);
    if (law.kind != Kind::Keep) {
      const std::vector<std::string> names = law.kind == Kind::Voice ? lane->voices : law.kind == Kind::Length ? textsOf(lane->lengths) : textsOf(lane->dynamics);
      drawn = law.kind == Kind::Voice ? "voice" : law.kind == Kind::Pitch ? "pitch" : law.kind == Kind::Length ? "length" : "dynamic";
      std::set<std::string> each;
      for (const auto& w : law.weights)
        each.insert(" " + (law.kind == Kind::Pitch ? std::to_string(w.of) : names.at(static_cast<std::size_t>(w.of))) +
                    "=" + std::to_string(w.weight));
      for (const std::string& w : each) drawn += w;
    }
    if (law.loop) drawn += " loop " + std::to_string(*law.loop);
    if (law.again) drawn += *law.again == groovespec::Law::Again::Redraw ? " redraw" : " repeat";
    laws += drawn + " in " +
            (law.in ? showInts(*law.in) : "absent") + " by " + groovespec::keyText(law.key) + "; ";
  }
  if (wantLaws != laws) {
    return line(file, base + "laws", wantLaws.empty() ? "none" : wantLaws, laws.empty() ? "none" : laws);
  }
  std::string wantChanges, changes;
  if (const json::Value* given = member(*want, "changes")) {
    for (const auto& c : given->items) {
      wantChanges += required(c, "type", json::Value::Type::String).text + " from " +
                     required(c, "start", json::Value::Type::String).text + " at";
      for (const auto& time : required(c, "at", json::Value::Type::Array).items) {
        wantChanges += " " + time.text;
      }
      wantChanges += "; ";
    }
  }
  for (const auto& c : lane->changes) {
    changes += (c.type == groovespec::Change::Type::Construction ? "construction" : "reduction") +
               (" from " + timeText(c.start)) + " at";
    for (const auto& time : c.at) {
      changes += " " + timeText(time);
    }
    changes += "; ";
  }
  if (wantChanges != changes) {
    return line(file, base + "changes", wantChanges, changes);
  }
  std::string wantShifts, shifts;
  if (const json::Value* given = member(*want, "shifts")) {
    for (const auto& s : given->items) {
      wantShifts += required(s, "at", json::Value::Type::String).text + " to " +
                    std::to_string(required(s, "offset", json::Value::Type::Integer).integer) + "; ";
    }
  }
  for (const auto& s : lane->shifts) {
    shifts += timeText(s.at) + " to " + std::to_string(s.offset) + "; ";
  }
  if (wantShifts != shifts) {
    return line(file, base + "shifts", wantShifts, shifts);
  }
  const auto showBreaks = [](const std::vector<std::pair<std::string, std::string>>& v) {
    std::string out = "[";
    for (std::size_t i = 0; i < v.size(); ++i) {
      out += (i > 0 ? ", " : "") + v[i].second + " in " + v[i].first;
    }
    return out + "]";
  };
  std::vector<std::pair<std::string, std::string>> wantBreaks, breaks;
  if (const json::Value* given = member(*want, "breaks")) {
    for (const auto& b : given->items) {
      wantBreaks.emplace_back(required(b, "every", json::Value::Type::String).text,
                              required(b, "length", json::Value::Type::String).text);
    }
  }
  for (const auto& b : lane->breaks) {
    breaks.emplace_back(timeText(b.every), timeText(b.length));
  }
  if (wantBreaks != breaks) {
    return line(file, base + "breaks", showBreaks(wantBreaks), showBreaks(breaks));
  }
  const json::Value* wantThen = member(*want, "then");
  const std::size_t stretches = wantThen ? wantThen->items.size() : 0;
  for (std::size_t i = 0; i < std::min(stretches, lane->then.size()); ++i) {
    const json::Value& item = wantThen->items[i];
    const std::string at = base + "then/" + std::to_string(i) + "/";
    const std::string& wantAt = required(item, "at", json::Value::Type::String).text;
    if (const std::string is = timeText(lane->then[i].at); wantAt != is) {
      return line(file, at + "at", quoted(wantAt), quoted(is));
    }
    const std::string d = compareLane(file, at + "lane/", &required(item, "lane", json::Value::Type::Object), &lane->then[i].lane);
    if (!d.empty()) return d;
    if (!lane->then[i].lane.then.empty() || lane->then[i].lane.name != lane->name || lane->then[i].lane.stratum != lane->stratum) {
      return line(file, at + "lane", "the same lane, which does not change again", "another");
    }
  }
  if (stretches != lane->then.size()) {
    return line(file, base + "then", std::to_string(stretches), std::to_string(lane->then.size()));
  }
  if (const json::Value* asked = member(*want, "sounds")) return compareSounds(file, base + "sounds", *asked, *lane, 0, nullptr);
  return "";
}

// The first difference between a case's expectation and what perform returned.
std::string compareLanes(const std::string& file, const std::string& at, const json::Value& lanes,
                         const std::vector<PerformedLane>& performed) {
  std::vector<std::string> expected;
  for (const auto& m : lanes.members) {
    expected.push_back(m.key);
  }
  std::sort(expected.begin(), expected.end());
  std::vector<std::string> got;
  for (const auto& lane : performed) {
    got.push_back(lane.name);
  }
  std::sort(got.begin(), got.end());
  if (expected != got) {
    const auto names = [](const std::vector<std::string>& v) {
      std::string out = "[";
      for (std::size_t i = 0; i < v.size(); ++i) {
        out += (i > 0 ? ", " : "") + quoted(v[i]);
      }
      return out + "]";
    };
    return line(file, at + "lanes", names(expected), names(got));
  }
  for (const std::string& name : got) {
    const auto lane = std::find_if(performed.begin(), performed.end(),
                                   [&](const PerformedLane& l) { return l.name == name; });
    const json::Value* want = member(lanes, name);
    if (want == nullptr || want->type != json::Value::Type::Object) {
      throw CaseFileError("lane `" + name + "` is not an object");
    }
    const std::string d = compareLane(file, at + "lanes/" + name + "/", want, &*lane);
    if (!d.empty()) return d;
  }
  return "";
}

std::string compareMeter(const std::string& file, const std::string& at, const json::Value* want,
                         const std::optional<groovespec::EvaluatedMeter>& got) {
  if (want == nullptr || !got) {
    if (want == nullptr && !got) {
      return "";
    }
    return line(file, at + "meter", want ? "a meter" : "absent", got ? "a meter" : "absent");
  }
  const std::string pulse = groovespec::toString(got->pulse);
  const json::Value& wantPulse = required(*want, "pulse", json::Value::Type::String);
  if (wantPulse.text != pulse) {
    return line(file, at + "meter/pulse", quoted(wantPulse.text), quoted(pulse));
  }
  const json::Value& bar = required(*want, "bar", json::Value::Type::Integer);
  if (bar.integer != got->bar) {
    return line(file, at + "meter/bar", std::to_string(bar.integer), std::to_string(got->bar));
  }
  const json::Value& weights = required(*want, "weights", json::Value::Type::Array);
  if (intsOf(weights) != got->weights) {
    return line(file, at + "meter/weights", showInts(intsOf(weights)), showInts(got->weights));
  }
  return "";
}

// The first difference between an expected arrangement and the one performed.
std::string comparePassages(const std::string& file, const json::Value& expect, const Performance& p) {
  // Each passage gives its own meter, and the document gives none.
  if (p.meter || !p.lanes.empty()) {
    return line(file, p.meter ? "/expect/meter" : "/expect/lanes", "absent", "present");
  }
  std::map<std::string, const groovespec::PerformedPassage*> got;
  for (const auto& passage : p.passages) {
    got.emplace(passage.name, &passage);
  }
  std::map<std::string, const json::Value*> want;
  for (const auto& m : required(expect, "passages", json::Value::Type::Object).members) {
    want.emplace(m.key, &m.value);
  }
  const auto names = [](const auto& map) {
    std::string out;
    for (const auto& item : map) {
      out += (out.empty() ? "[" : ", ") + quoted(item.first);
    }
    return out + "]";
  };
  if (names(want) != names(got) || got.size() != p.passages.size()) {
    return line(file, "/expect/passages", names(want), names(got));
  }
  for (const auto& [name, passage] : want) {
    const std::string at = "/expect/passages/" + name + "/";
    std::string d = compareLanes(file, at, required(*passage, "lanes", json::Value::Type::Object),
                                 got.at(name)->lanes);
    if (d.empty()) {
      d = compareMeter(file, at, member(*passage, "meter"), got.at(name)->meter);
    }
    if (!d.empty()) {
      return d;
    }
  }
  const auto& entries = required(expect, "arrangement", json::Value::Type::Array).items;
  for (std::size_t i = 0; i < std::min(entries.size(), p.arrangement.size()); ++i) {
    const auto& entry = p.arrangement[i];
    const std::pair<const char*, std::string> fields[] = {
        {"passage", entry.passage}, {"start", timeText(entry.start)}, {"length", timeText(entry.length)}};
    for (const auto& [field, value] : fields) {
      const std::string& expected = required(entries[i], field, json::Value::Type::String).text;
      if (expected != value) {
        return line(file, "/expect/arrangement/" + std::to_string(i) + "/" + field, quoted(expected),
                    quoted(value));
      }
    }
    // It is part of a result only where the passage or the entry has a law that redraws.
    bool redraws = false;
    for (const auto& lane : got.at(entry.passage)->lanes)
      for (const auto& law : lane.laws) redraws = redraws || law.again == groovespec::Law::Again::Redraw;
    std::string wantGiven, given;
    if (const json::Value* laws = member(entries[i], "laws"))
      for (const auto& law : laws->members) {
        const json::Value* again = member(law.value, "again");
        wantGiven += law.key + " " + keepOf(law.value) + " " + (again ? again->text : "absent") + " by " +
                     required(law.value, "key", json::Value::Type::String).text + "; ";
      }
    for (const auto& each : entry.laws) {
      const bool redraw = each.law.again == groovespec::Law::Again::Redraw;
      redraws = redraws || redraw;
      given += each.lane + " " + keepOf(each.law) + " " + (redraw ? "redraw" : each.law.again ? "repeat" : "absent") + " by " +
               groovespec::keyText(each.law.key) + "; ";
    }
    const json::Value* playing = member(entries[i], "playing");
    const std::string wanted = playing ? std::to_string(playing->integer) : "absent";
    if (const std::string is = redraws ? std::to_string(entry.playing) : "absent"; wanted != is) {
      return line(file, "/expect/arrangement/" + std::to_string(i) + "/playing", wanted, is);
    }
    if (wantGiven != given) {
      return line(file, "/expect/arrangement/" + std::to_string(i) + "/laws", wantGiven.empty() ? "none" : wantGiven,
                  given.empty() ? "none" : given);
    }
    if (const json::Value* sounds = member(entries[i], "sounds"))
      for (const auto& asked : sounds->members) {
        const auto& lanes = got.at(entry.passage)->lanes;
        const auto lane = std::find_if(lanes.begin(), lanes.end(), [&](const PerformedLane& each) { return each.name == asked.key; });
        const std::string at = "/expect/arrangement/" + std::to_string(i) + "/sounds/" + asked.key;
        if (lane == lanes.end()) return line(file, at, "a lane", "none");
        const std::string d = compareSounds(file, at, asked.value, *lane, entry.playing, groovespec::lawOf(entry, asked.key));
        if (!d.empty()) return d;
      }
  }
  if (entries.size() != p.arrangement.size()) {
    return line(file, "/expect/arrangement", std::to_string(entries.size()),
                std::to_string(p.arrangement.size()));
  }
  return "";
}

std::string compareRefusals(const std::string& file, const json::Value& refused,
                            const std::vector<Refusal>& got) {
  const std::size_t shared = std::min(refused.items.size(), got.size());
  for (std::size_t i = 0; i < shared; ++i) {
    const json::Value& want = refused.items[i];
    const Refusal& r = got[i];
    const std::string base = "/expect/refused/" + std::to_string(i) + "/";
    const auto text = [&](std::string_view key) {
      const json::Value* v = member(want, key);
      return v == nullptr ? std::optional<std::string>() : std::optional<std::string>(v->text);
    };
    const auto number = [&](std::string_view key) {
      const json::Value* v = member(want, key);
      return v == nullptr ? std::optional<std::int64_t>() : std::optional<std::int64_t>(v->integer);
    };
    const auto quote = [](const std::optional<std::string>& s) {
      return s ? quoted(*s) : std::string("absent");
    };
    const auto optNum = [](const std::optional<std::int64_t>& n) {
      return n ? std::to_string(*n) : std::string("absent");
    };
    const auto cmpString = [&](const char* key, const std::optional<std::string>& have) {
      const std::optional<std::string> expect = text(key);
      if (expect != have) {
        return line(file, base + key, quote(expect), quote(have));
      }
      return std::string();
    };
    // A string field the case gives must equal the result's, even when both are
    // empty; one the case leaves out must be empty in the result.
    const auto cmpEmptyable = [&](const char* key, const std::string& have) {
      const std::optional<std::string> expect = text(key);
      if (expect) {
        if (*expect != have) {
          return line(file, base + key, quoted(*expect), quoted(have));
        }
      } else if (!have.empty()) {
        return line(file, base + key, "absent", quoted(have));
      }
      return std::string();
    };

    const std::string& wantKind = required(want, "kind", json::Value::Type::String).text;
    if (wantKind != r.kind) {
      return line(file, base + "kind", quoted(wantKind), quoted(r.kind));
    }
    std::string d = cmpString("pointer", r.pointer);
    if (d.empty()) {
      d = cmpEmptyable("construct", r.construct);
    }
    if (d.empty()) {
      d = cmpEmptyable("name", r.name);
    }
    if (d.empty()) {
      d = cmpEmptyable("passage", r.passage);
    }
    if (d.empty()) {
      const auto have = r.statement ? std::optional<std::int64_t>(
                                          static_cast<std::int64_t>(*r.statement))
                                    : std::optional<std::int64_t>();
      if (number("statement") != have) {
        d = line(file, base + "statement", optNum(number("statement")), optNum(have));
      }
    }
    if (d.empty()) {
      d = cmpEmptyable("lane", r.lane);
    }
    if (d.empty()) {
      d = cmpString("unsupported", member(want, "unsupported") != nullptr
                                       ? std::optional<std::string>(r.unsupported)
                                       : std::optional<std::string>());
    }
    const auto cmpNumber = [&](const char* key, std::int64_t have) {
      const std::optional<std::int64_t> expect = number(key);
      if (expect && *expect != have) {
        return line(file, base + key, std::to_string(*expect), std::to_string(have));
      }
      return std::string();
    };
    if (d.empty()) {
      d = cmpNumber("needs", r.needs);
    }
    if (d.empty()) {
      d = cmpNumber("limit", r.limit);
    }
    if (d.empty()) {
      d = cmpNumber("line", static_cast<std::int64_t>(r.line));
    }
    if (d.empty()) {
      d = cmpNumber("column", static_cast<std::int64_t>(r.column));
    }
    if (!d.empty()) {
      return d;
    }
  }
  if (refused.items.size() != got.size()) {
    return line(file, "/expect/refused", std::to_string(refused.items.size()),
                std::to_string(got.size()));
  }
  return "";
}

// The first difference between what a case expects and what performing its document gave.
std::string compareResult(const std::string& file, const json::Value& expect,
                          const std::variant<Performance, std::vector<Refusal>>& result) {
  const json::Value* expectLanes = member(expect, "lanes");
  const json::Value* expectRefused = member(expect, "refused");
  const json::Value* expectPassages = member(expect, "passages");
  const std::string wanted = expectLanes != nullptr      ? "lanes"
                             : expectPassages != nullptr ? "passages"
                                                         : "refused";
  if (const auto* performance = std::get_if<Performance>(&result)) {
    const std::string got = performance->arrangement.empty() ? "lanes" : "passages";
    if (wanted != got) {
      return line(file, "/expect", quoted(wanted), quoted(got));
    }
    if (expectPassages != nullptr) {
      return comparePassages(file, expect, *performance);
    }
    const std::string lanes = compareLanes(file, "/expect/", *expectLanes, performance->lanes);
    return lanes.empty() ? compareMeter(file, "/expect/", member(expect, "meter"), performance->meter)
                         : lanes;
  }
  const auto& refusals = std::get<std::vector<Refusal>>(result);
  if (expectRefused == nullptr) {
    return line(file, "/expect", quoted(wanted),
                refusals.empty() ? std::string("\"refused\", with no refusals")
                                 : "\"refused\", first kind " + quoted(refusals.front().kind));
  }
  return compareRefusals(file, *expectRefused, refusals);
}

// The first difference as one string, or empty. Throws CaseFileError for a case
// file that is itself wrong.
std::string runCase(const std::string& file, const json::Value& c, const std::string& prefix,
                    const std::string& suffix) {
  if (c.type != json::Value::Type::Object) {
    throw CaseFileError("the case is not a JSON object");
  }
  const json::Value& name = required(c, "case", json::Value::Type::String);
  if (file != prefix + name.text + suffix) {
    throw CaseFileError("`case` is not the file's name");
  }
  const json::Value& expect = required(c, "expect", json::Value::Type::Object);
  const json::Value* expectLanes = member(expect, "lanes");
  const json::Value* expectRefused = member(expect, "refused");
  const json::Value* expectPassages = member(expect, "passages");
  if ((expectLanes != nullptr) + (expectPassages != nullptr) + (expectRefused != nullptr) != 1) {
    throw CaseFileError("`expect` must hold exactly one of `lanes`, `passages` and `refused`");
  }
  if (expectLanes != nullptr) {
    required(expect, "lanes", json::Value::Type::Object);
  } else if (expectRefused != nullptr) {
    for (const auto& item : required(expect, "refused", json::Value::Type::Array).items) {
      required(item, "kind", json::Value::Type::String);
    }
  }

  std::string text;
  if (const json::Value* d = member(c, "document")) {
    if (d->type != json::Value::Type::Object) {
      throw CaseFileError("`document` is not an object");
    }
    text = toText(*d);
    if (expectRefused != nullptr && !expectRefused->items.empty()) {
      const json::Value& first = expectRefused->items.front();
      if (required(first, "kind", json::Value::Type::String).text == "malformed" && member(first, "pointer") == nullptr) {
        throw CaseFileError("a `document` case expects `malformed` with no pointer");
      }
    }
  } else if (member(c, "documentText") != nullptr) {
    text = required(c, "documentText", json::Value::Type::String).text;
  } else if (member(c, "documentHex") != nullptr) {
    text = fromHex(required(c, "documentHex", json::Value::Type::String).text);
  } else {
    throw CaseFileError("no document key");
  }

  std::optional<Capabilities> caps;
  if (const json::Value* declared = member(c, "capabilities")) {
    auto read = groovespec::readCapabilities(toText(*declared));
    if (std::holds_alternative<Error>(read)) {
      throw CaseFileError("`capabilities` is refused");
    }
    caps = std::get<Capabilities>(read);
  }

  const std::string difference = compareResult(file, expect, groovespec::perform(text, caps));
  // What is refused at version 3 to 8 is refused at 9, but for the cases named as what 9 allows.
  const auto endsIn = [&](const std::string& end) {
    return file.size() > end.size() && file.compare(file.size() - end.size(), end.size(), end) == 0;
  };
  const bool allowedAt9 = endsIn("-in-version-3.json") || endsIn("-in-version-4.json") || endsIn("-in-version-5.json") || endsIn("-in-version-6.json") || endsIn("-in-version-7.json") || endsIn("-in-version-8.json");
  const std::string raised = groovespec::testing::raised(text, expectRefused != nullptr ? '3' : '1');
  if (!difference.empty() || allowedAt9 || raised.empty()) {
    return difference;
  }
  ++casesRaised;
  return compareResult(file + ", raised to version 9", expect, groovespec::perform(raised, caps));
}

// A marker line: exactly `<!-- case: <name> document -->` or `... expect -->`, where
// <name> is `readme` or `readme-` and digits. Sets name and part when it is one.
bool parseMarker(const std::string& line, std::string& name, std::string& part) {
  const std::string head = "<!-- case: ";
  const std::string tail = " -->";
  if (line.size() < head.size() + tail.size() || line.compare(0, head.size(), head) != 0 ||
      line.compare(line.size() - tail.size(), tail.size(), tail) != 0) {
    return false;
  }
  const std::string inner = line.substr(head.size(), line.size() - head.size() - tail.size());
  const std::size_t space = inner.find(' ');
  if (space == std::string::npos) {
    return false;
  }
  const std::string n = inner.substr(0, space);
  const std::string p = inner.substr(space + 1);
  if (p != "document" && p != "expect") {
    return false;
  }
  if (n != "readme") {
    if (n.compare(0, 7, "readme-") != 0 || n.size() == 7) {
      return false;
    }
    for (std::size_t i = 7; i < n.size(); ++i) {
      if (n[i] < '0' || n[i] > '9') {
        return false;
      }
    }
  }
  name = n;
  part = p;
  return true;
}

bool isDocumentMarker(const std::string& line) {
  std::string name;
  std::string part;
  return parseMarker(line, name, part) && part == "document";
}

// The README's lines: split at `\n`, one trailing `\r` removed from each.
std::vector<std::string> readmeLines() {
  std::ifstream in(std::filesystem::path(GROOVESPEC_SOURCE_DIR) / "README.md", std::ios::binary);
  std::stringstream buffer;
  buffer << in.rdbuf();
  const std::string text = buffer.str();
  std::vector<std::string> lines;
  std::size_t start = 0;
  while (true) {
    const std::size_t end = text.find('\n', start);
    std::string l = text.substr(start, end == std::string::npos ? std::string::npos : end - start);
    if (!l.empty() && l.back() == '\r') {
      l.pop_back();
    }
    lines.push_back(l);
    if (end == std::string::npos) {
      break;
    }
    start = end + 1;
  }
  return lines;
}

std::string runFile(const std::filesystem::path& path) {
  const std::string file = path.filename().string();
  std::ifstream in(path, std::ios::binary);
  std::stringstream buffer;
  buffer << in.rdbuf();
  const auto parsed = json::parse(buffer.str());
  if (const auto* err = std::get_if<json::ParseError>(&parsed)) {
    return file + ": the case file is not JSON at " + std::to_string(err->line) + ":" +
           std::to_string(err->column) + ": " + err->reason;
  }
  try {
    return runCase(file, std::get<json::Value>(parsed), "", ".json");
  } catch (const CaseFileError& e) {
    return file + ": case file error: " + e.what();
  } catch (const std::exception& e) {
    return file + ": the runner failed on this file: " + e.what();
  }
}

// The block after a marker at lines[index]: blank lines, a ```json line, then lines up
// to the next ``` line. Returns false when there is no such block.
bool blockAfter(const std::vector<std::string>& lines, std::size_t index, std::string& block) {
  std::size_t i = index + 1;
  while (i < lines.size() && lines[i].find_first_not_of(" \t\v\f") == std::string::npos) {
    ++i;
  }
  if (i >= lines.size() || lines[i] != "```json") {
    return false;
  }
  ++i;
  block.clear();
  bool first = true;
  while (i < lines.size() && lines[i] != "```") {
    if (!first) {
      block += '\n';
    }
    block += lines[i];
    first = false;
    ++i;
  }
  return i < lines.size();
}

// The README's document or expected result of the case `wanted`.
std::string readmeBlock(const std::string& wanted, const std::string& wantedPart) {
  const std::vector<std::string> lines = readmeLines();
  for (std::size_t n = 0; n < lines.size(); ++n) {
    std::string name, part, block;
    if (parseMarker(lines[n], name, part) && name == wanted && part == wantedPart && blockAfter(lines, n, block)) {
      return block;
    }
  }
  return "";
}

// Runs every case in the README. Each fault is an ADD_FAILURE; returns the cases run.
std::size_t runReadmeCases() {
  const std::vector<std::string> lines = readmeLines();
  std::map<std::pair<std::string, std::string>, std::string> blocks;
  std::set<std::string> names;
  bool found = false;
  for (std::size_t n = 0; n < lines.size(); ++n) {
    std::string name;
    std::string part;
    if (!parseMarker(lines[n], name, part)) {
      continue;
    }
    found = true;
    names.insert(name);
    if (blocks.count({name, part}) != 0) {
      ADD_FAILURE() << "README.md: " << name << " has two " << part << " markers";
      continue;
    }
    std::string block;
    if (!blockAfter(lines, n, block)) {
      ADD_FAILURE() << "README.md: the " << name << " " << part
                    << " marker is not followed by a json block";
      continue;
    }
    blocks[{name, part}] = block;
  }
  if (!found) {
    ADD_FAILURE() << "README.md: no case markers";
  }
  std::size_t ran = 0;
  for (const std::string& name : names) {
    const std::string file = "README.md#" + name;
    const auto doc = blocks.find({name, "document"});
    const auto exp = blocks.find({name, "expect"});
    if (doc == blocks.end() || exp == blocks.end()) {
      // A marker that has a block is reported above only when its partner is gone.
      const bool lacksDocument = doc == blocks.end();
      ADD_FAILURE() << "README.md: " << name << " has no "
                    << (lacksDocument ? "document" : "expect") << " marker";
      continue;
    }
    bool parsedBoth = true;
    for (const std::string* text : {&doc->second, &exp->second}) {
      const auto parsed = json::parse(*text);
      if (const auto* err = std::get_if<json::ParseError>(&parsed)) {
        ADD_FAILURE() << file << ": a block is not JSON at " << err->line << ":" << err->column
                      << ": " << err->reason;
        parsedBoth = false;
        break;
      }
    }
    if (!parsedBoth) {
      continue;
    }
    std::string caseText = "{\"case\": ";
    writeString(caseText, name);
    caseText += ", \"description\": ";
    writeString(caseText, "The README's document " + name);
    caseText += ", \"document\": " + doc->second + ", \"expect\": " + exp->second + "}";
    const auto built = json::parse(caseText);
    if (std::holds_alternative<json::ParseError>(built)) {
      ADD_FAILURE() << file << ": the case could not be built";
      continue;
    }
    ++ran;
    std::string difference;
    try {
      difference = runCase(file, std::get<json::Value>(built), "README.md#", "");
    } catch (const CaseFileError& e) {
      difference = file + ": case file error: " + e.what();
    } catch (const std::exception& e) {
      difference = file + ": the runner failed on this case: " + e.what();
    }
    if (!difference.empty()) {
      ADD_FAILURE() << difference;
    }
  }
  if (names.count("readme") == 0) {
    ADD_FAILURE() << "README.md: there is no case named readme";
  }
  return ran;
}

}  // namespace

// The README shows a passage that plays twice, once with each word. The two documents differ in the
// word alone, the playings are equal in one and not in the other, and the first is the same in both.
TEST(Conformance, TheReadmeRepeatsAndRedraws) {
  const std::string repeat = readmeBlock("readme-17", "document"), redraw = readmeBlock("readme-18", "document");
  std::string changed = repeat;
  const std::size_t word = changed.find("\"repeat\"");
  ASSERT_NE(word, std::string::npos);
  EXPECT_EQ(changed.replace(word, 8, "\"redraw\""), redraw);
  const auto playings = [](const std::string& text) {
    std::vector<std::vector<std::int64_t>> out;
    const auto result = groovespec::perform(text);
    const auto* p = std::get_if<Performance>(&result);
    if (p == nullptr) {
      return out;
    }
    for (const auto& entry : p->arrangement) {
      out.emplace_back();
      for (std::int64_t pulse = 0; pulse < 16 * entry.length.num / entry.length.den; ++pulse) {
        if (groovespec::sounds(p->passages.at(0).lanes.at(0), pulse, entry.playing)) {
          out.back().push_back(pulse);
        }
      }
    }
    return out;
  };
  const auto same = playings(repeat), anew = playings(redraw);
  ASSERT_EQ(same.size(), 2u);
  ASSERT_EQ(anew.size(), 2u);
  EXPECT_EQ(same[0], same[1]);
  EXPECT_NE(anew[0], anew[1]);
  EXPECT_EQ(same[0], anew[0]);
}

TEST(Conformance, AllCases) {
  // Independent of the extraction below: one `document` marker line per README case.
  std::size_t readmeCases = 0;
  for (const auto& l : readmeLines()) {
    if (isDocumentMarker(l)) {
      ++readmeCases;
    }
  }
  for (const auto& stray : strayFiles()) {
    ADD_FAILURE() << "conformance/" << stray
                  << ": not a case (a case is a lower-case .json directly in conformance/; "
                     "README.md is the only other file)";
  }
  std::size_t ran = 0;
  std::set<std::string> names;
  for (const auto& path : caseFiles()) {
    const std::string difference = runFile(path);
    ++ran;
    if (!difference.empty()) {
      ADD_FAILURE() << difference;
    }
    if (!names.insert(path.stem().string()).second) {
      ADD_FAILURE() << path.filename().string() << ": the case name is not unique";
    }
  }
  // Independent of the loop above: every entry is a case that ran, a stray reported
  // above, or the README.
  std::size_t readmeFiles = 0;
  for (const auto& p : allEntries()) {
    readmeFiles += isReadme(p) ? 1 : 0;
  }
  ran += runReadmeCases();
  EXPECT_EQ(ran, allEntries().size() - strayFiles().size() - readmeFiles + readmeCases);
  EXPECT_GT(ran, 0u);
  EXPECT_GT(casesRaised, 240u);
}
