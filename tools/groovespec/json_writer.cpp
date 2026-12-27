// SPDX-License-Identifier: Apache-2.0
#include "json_writer.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <set>
#include <string>

namespace groovespec::command {
namespace {

std::string number(std::int64_t value) { return std::to_string(value); }

std::string fraction(std::int64_t num, std::int64_t den) {
  return quoted(number(num) + "/" + number(den));
}
std::string fraction(const Time& t) { return fraction(t.num, t.den); }

// `write(item)` of each item, with commas between, inside `open` and `close`.
template <class Items, class Write>
std::string list(char open, const Items& items, char close, Write write) {
  std::string out(1, open);
  bool first = true;
  for (const auto& item : items) {
    if (!first) out += ", ";
    first = false;
    out += write(item);
  }
  return out + close;
}

std::string numbers(const std::vector<std::int64_t>& values) {
  return list('[', values, ']', number);
}

// The members of a law, of which `draws` are those that say what it draws.
std::string lawOfMembers(const PerformedLaw& law, const std::string& draws) {
  return "{" + draws + (law.in ? ", \"in\": " + numbers(*law.in) : "") + (law.loop ? ", \"loop\": " + number(*law.loop) : "") +
         (law.again ? std::string(", \"again\": ") + (law.again == Law::Again::Redraw ? "\"redraw\"" : "\"repeat\"") : "") +
         ", \"key\": " + quoted(keyText(law.key)) + "}";
}

// A law of `Keep`.
std::string keepLaw(const PerformedLaw& law) {
  std::string draws = "\"keep\": " + fraction(law.keep.num, law.keep.den);
  if (law.moving)
    draws += ", \"to\": " + fraction(law.moving->to.num, law.moving->to.den) + ", \"span\": [" + fraction(law.moving->from) + ", " + fraction(law.moving->until) + "]";
  return lawOfMembers(law, draws);
}

// All of `l` but its name.
std::string facts(const PerformedLane& l) {
  const std::vector<std::int64_t>& onsets = l.hits.onsets.pulses;
  std::vector<std::int64_t> accented, levels;
  for (std::size_t i = 0; i < onsets.size(); ++i) {
    if (l.hits.levels[i] == 0) continue;
    accented.push_back(onsets[i]);
    levels.push_back(l.hits.levels[i]);
  }
  std::string out = "{\"pulse\": " + fraction(l.pulse.num, l.pulse.den);
  if (l.stratum) out += ", \"stratum\": " + quoted(*l.stratum);
  out += ", \"period\": " + number(l.hits.onsets.period) + ", \"onsets\": " + numbers(onsets) +
         ", \"accented\": " + numbers(accented) + ", \"levels\": " + numbers(levels);
  const auto draws = [&](Law::Kind kind) {
    return std::any_of(l.laws.begin(), l.laws.end(), [&](const PerformedLaw& law) { return law.kind == kind; });
  };
  if (!l.voices.empty() && !draws(Law::Kind::Voice))
    out += ", \"voice\": " + list('[', l.hits.voices, ']', [&](std::int32_t voice) {
             return quoted(l.voices[static_cast<std::size_t>(voice)]);
           });
  if (l.unit)
    out += ", \"pitchUnit\": " + fraction(l.unit->num, l.unit->den) +
           (l.origin ? ", \"origin\": " + quoted(noteName(*l.origin)) : "") +
           (draws(Law::Kind::Pitch) ? "" : ", \"pitch\": " + numbers(l.hits.steps));
  const auto lengthOf = [&](std::int64_t place) { return toString(l.lengths[static_cast<std::size_t>(place)]); };
  const auto dynamicOf = [&](std::int64_t place) { return toString(l.dynamics[static_cast<std::size_t>(place)]); };
  if (!l.lengths.empty() && !draws(Law::Kind::Length))
    out += ", \"length\": " + list('[', l.hits.lengths, ']', [&](std::int32_t place) { return quoted(lengthOf(place)); });
  if (!l.dynamics.empty() && !draws(Law::Kind::Dynamic))
    out += ", \"dynamic\": " + list('[', l.hits.dynamics, ']', [&](std::int32_t place) { return quoted(dynamicOf(place)); });
  if (!l.laws.empty())
    out += ", \"laws\": " + list('[', l.laws, ']', [&](const PerformedLaw& law) {
             if (law.kind == Law::Kind::Keep) return keepLaw(law);
             const auto weights = [&](const char* kind, const auto& nameOf) {
               return std::string("\"") + kind + "\": " + list('{', law.weights, '}', [&](const Weight& each) {
                        return quoted(nameOf(each.of)) + ": " + number(each.weight);
                      });
             };
             return lawOfMembers(law, law.kind == Law::Kind::Voice   ? weights("voice", [&](std::int64_t of) { return l.voices[static_cast<std::size_t>(of)]; })
                     : law.kind == Law::Kind::Pitch   ? weights("pitch", number)
                     : law.kind == Law::Kind::Length  ? weights("length", lengthOf)
                                                      : weights("dynamic", dynamicOf));
           });
  if (!l.changes.empty())
    out += ", \"changes\": " + list('[', l.changes, ']', [](const Change& c) {
             const bool builds = c.type == Change::Type::Construction;
             return std::string("{\"type\": ") + (builds ? "\"construction\"" : "\"reduction\"") +
                    ", \"start\": " + fraction(c.start) +
                    ", \"at\": " + list('[', c.at, ']', [](const Time& t) { return fraction(t); }) +
                    "}";
           });
  if (!l.shifts.empty())
    out += ", \"shifts\": " + list('[', l.shifts, ']', [](const Shift& s) {
             return "{\"at\": " + fraction(s.at) + ", \"offset\": " + number(s.offset) + "}";
           });
  if (!l.breaks.empty())
    out += ", \"breaks\": " + list('[', l.breaks, ']', [](const Break& b) {
             return "{\"every\": " + fraction(b.every) + ", \"length\": " + fraction(b.length) + "}";
           });
  if (!l.then.empty())
    out += ", \"then\": " + list('[', l.then, ']', [](const ChangedLane& each) {
             return "{\"at\": " + fraction(each.at) + ", \"lane\": " + facts(each.lane) + "}";
           });
  return out + "}";
}

std::string lane(const PerformedLane& l) { return quoted(l.name) + ": " + facts(l); }

// The members "lanes" and "meter", without braces.
std::string part(const std::vector<PerformedLane>& lanes, const std::optional<EvaluatedMeter>& meter) {
  std::string out = "\"lanes\": " + list('{', lanes, '}', lane);
  if (meter)
    out += ", \"meter\": {\"pulse\": " + fraction(meter->pulse.num, meter->pulse.den) +
           ", \"bar\": " + number(meter->bar) + ", \"weights\": " + numbers(meter->weights) + "}";
  return out;
}

std::string refusal(const Refusal& r) {
  std::string out = "{\"kind\": " + quoted(r.kind);
  const auto text = [&](const char* key, const std::string& value) {
    if (!value.empty()) out += std::string(", \"") + key + "\": " + quoted(value);
  };
  if (r.pointer) out += ", \"pointer\": " + quoted(*r.pointer);
  text("passage", r.passage);
  if (r.statement) out += ", \"statement\": " + std::to_string(*r.statement);
  text("lane", r.lane);
  text("unsupported", r.unsupported);
  text("construct", r.construct);
  const bool missing = r.kind == "missing-capability";  // it has all three, used or not
  if (missing || !r.name.empty()) out += ", \"name\": " + quoted(r.name);
  if (missing || r.needs != 0) out += ", \"needs\": " + number(r.needs);
  if (missing || r.limit != 0) out += ", \"limit\": " + number(r.limit);
  out += ", \"line\": " + std::to_string(r.line) + ", \"column\": " + std::to_string(r.column);
  text("reason", r.reason);
  return out + "}";
}

}  // namespace

std::string quoted(std::string_view text) {
  static const char* const kHex = "0123456789abcdef";
  std::string out = "\"";
  for (const char ch : text) {
    const auto c = static_cast<unsigned char>(ch);
    if (ch == '"' || ch == '\\') {
      out += '\\';
      out += ch;
    } else if (c < 0x20) {
      out += "\\u00";
      out += kHex[c >> 4];
      out += kHex[c & 15];
    } else {
      out += ch;
    }
  }
  return out + '"';
}

std::string toJson(const Performance& p) {
  // An arrangement is never empty, so an empty one is a document with statements.
  if (p.arrangement.empty()) return "{" + part(p.lanes, p.meter) + "}";
  std::set<std::string> redrawn;  // the passages in which it matters how often they have played
  for (const PerformedPassage& passage : p.passages)
    for (const PerformedLane& lane : passage.lanes)
      for (const PerformedLaw& law : lane.laws)
        if (law.again == Law::Again::Redraw) redrawn.insert(passage.name);
  return "{\"passages\": " + list('{', p.passages, '}', [](const PerformedPassage& passage) {
           return quoted(passage.name) + ": {" + part(passage.lanes, passage.meter) + "}";
         }) + ", \"arrangement\": " + list('[', p.arrangement, ']', [&](const PlacedPassage& e) {
           const bool redraws = std::any_of(e.laws.begin(), e.laws.end(), [](const GivenLaw& given) { return given.law.again == Law::Again::Redraw; });
           return "{\"passage\": " + quoted(e.passage) + ", \"start\": " + fraction(e.start) +
                  ", \"length\": " + fraction(e.length) +
                  (redraws || redrawn.count(e.passage) ? ", \"playing\": " + number(e.playing) : "") +
                  (e.laws.empty() ? "" : ", \"laws\": " + list('{', e.laws, '}', [](const GivenLaw& given) { return quoted(given.lane) + ": " + keepLaw(given.law); })) + "}";
         }) + "}";
}

std::string toJson(const std::vector<Refusal>& refusals) {
  return "{\"refused\": " + list('[', refusals, ']', refusal) + "}";
}

std::string toJson(const Capabilities& c) {
  // A later version only where it is needed, so an engine that reads version 3 can read this.
  const bool changes = c.maxChanges > 0 || c.operators.count("moduli") || c.movingKeep || c.grid;
  const bool notes = c.lengths || c.dynamics || c.laws.count("length") || c.laws.count("dynamic") || (c.pitch && (c.pitch->notes || c.pitch->anyUnit || (c.pitch->low == INT64_MIN && c.pitch->high == INT64_MAX)));
  std::string out = std::string("{\"capabilitiesVersion\": ") +
                    (changes ? "7" : notes ? "6" : !c.laws.empty() ? "5" : c.maxVoices > 1 || c.pitch ? "4" : "3");
  const auto member = [&](const char* key, const std::string& value) {
    out += std::string(",\n \"") + key + "\": " + value;
  };
  const auto flag = [&](const char* key, bool value) { member(key, value ? "true" : "false"); };
  const auto limit = [&](const char* key, const std::optional<std::int64_t>& value) {
    if (value) member(key, number(*value));
  };
  member("operators", list('[', c.operators, ']', quoted));
  flag("accent", c.accent);
  if (c.accent) member("accentLevels", number(c.accentLevels));
  member("processes", list('[', c.processes, ']', quoted));
  if (!c.laws.empty()) member("laws", list('[', c.laws, ']', quoted));
  if (c.maxVoices > 1) member("maxVoices", number(c.maxVoices));
  if (c.pitch) {
    std::vector<std::string> parts;
    if (!c.pitch->anyUnit)
      parts.push_back("\"units\": " + list('[', c.pitch->units, ']', [](const Pulse& unit) { return quoted(toString(unit) + " octave"); }));
    if (c.pitch->low != INT64_MIN || c.pitch->high != INT64_MAX)
      parts.push_back("\"range\": " + numbers({c.pitch->low, c.pitch->high}));
    if (c.pitch->notes)
      parts.push_back("\"notes\": [" + quoted(noteName(c.pitch->notes->first)) + ", " + quoted(noteName(c.pitch->notes->second)) + "]");
    member("pitch", list('{', parts, '}', [](const std::string& part) { return part; }));
  }
  if (c.lengths) flag("lengths", true);
  if (c.dynamics) flag("dynamics", true);
  if (c.maxChanges > 0) member("maxChanges", number(c.maxChanges));
  if (c.movingKeep) flag("movingKeep", true);
  if (c.grid) flag("grid", true);
  limit("maxLanes", c.maxLanes);
  limit("maxPeriod", c.maxPeriod);
  if (c.pulses)
    member("pulses",
           list('[', *c.pulses, ']', [](const Pulse& p) { return fraction(p.num, p.den); }));
  flag("arrangement", c.arrangement);
  if (c.arrangement) {
    limit("maxPassages", c.maxPassages);
    limit("maxEntries", c.maxEntries);
  }
  return out + "}\n";
}

}  // namespace groovespec::command
