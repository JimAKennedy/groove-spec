// SPDX-License-Identifier: Apache-2.0
//
// The C functions that groovespec.mjs calls. Nobody else should: what they take and give
// changes with that file.
#include <emscripten.h>
#include <groovespec/capabilities.h>
#include <groovespec/document.h>
#include <groovespec/perform.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include "json_writer.h"
#include "place.h"

namespace {

using namespace groovespec;

enum State { kPerformed, kRefused, kBadDeclaration };

constexpr std::int64_t kMostInABlock = std::int64_t{1} << 20;  // pulses, over every lane
constexpr std::int64_t kMostCounted = std::int64_t{1} << 53;   // what a JavaScript number can

// groovespec.mjs reads these from memory, 48 bytes each. What a hit's lane does not give is not a
// number in `step` and `length`, and -1 in `voice` and `dynamic`.
struct Hit {
  double at, pulse, step, length;
  std::int32_t lane, level, voice, dynamic;
};
static_assert(sizeof(Hit) == 48);

// A lane for as long as one entry plays it, or for ever.
struct Part {
  const PerformedLane* lane;
  std::int32_t place;  // among `lanes`
  Time start;
  std::int64_t pulses;
  bool cut;  // whether there are more than that
  std::int64_t playing = 0;  // of the entry
  const PerformedLaw* law = nullptr;  // that a grid gives the lane in the entry
};

struct Piece {
  State state = kPerformed;
  std::string json;   // the result, or what is wrong with the declaration
  std::string lanes;  // [name, [voice]] of each, in the order of the spec, as JSON
  double length = -1;
  Performance performance;
  std::vector<Part> parts;  // these point into `performance`
  std::vector<Hit> hits;
};

std::string namesOf(const Document& document) {
  std::string out = "[";
  for (const Lane& lane : document.lanes) {
    if (out.size() > 1) out += ", ";
    out += "[" + command::quoted(lane.name) + ", [";
    for (std::size_t i = 0; i < lane.voices.size(); ++i) out += (i > 0 ? ", " : "") + command::quoted(lane.voices[i]);
    out += "]]";
  }
  return out + "]";
}

long double wholeNotes(Time t) {
  return static_cast<long double>(t.num) / static_cast<long double>(t.den);
}

// When a pulse sounds: its exact time, rounded once. It never falls as `p` grows, which is
// what lets blocks end to end give each hit once.
double timeOf(const Part& part, std::int64_t p) {
  const Pulse& pulse = part.lane->pulse;
  return static_cast<double>(wholeNotes(part.start) + static_cast<long double>(p) *
                                                          static_cast<long double>(pulse.num) /
                                                          static_cast<long double>(pulse.den));
}

// The first pulse at or after `time`, or `part.pulses` when there is none.
std::int64_t firstFrom(const Part& part, double time) {
  std::int64_t low = 0, high = part.pulses;
  while (low < high) {
    const std::int64_t middle = low + (high - low) / 2;
    if (timeOf(part, middle) < time)
      low = middle + 1;
    else
      high = middle;
  }
  return low;
}

std::vector<Part> partsOf(const Performance& performance, const Document& document) {
  const auto placeOf = [&](const std::string& name) {
    const auto at = std::find_if(document.lanes.begin(), document.lanes.end(),
                                 [&](const Lane& lane) { return lane.name == name; });
    return static_cast<std::int32_t>(at - document.lanes.begin());
  };
  std::vector<Part> parts;
  for (const PerformedLane& lane : performance.lanes)
    parts.push_back({&lane, placeOf(lane.name), {}, kMostCounted, true});
  for (const PlacedPassage& entry : performance.arrangement) {
    const auto passage =
        std::find_if(performance.passages.begin(), performance.passages.end(),
                     [&](const PerformedPassage& p) { return p.name == entry.passage; });
    for (const PerformedLane& lane : passage->lanes) {
      // An entry is a whole number of pulses of each of its lanes (design §3.7).
      const __int128 pulses = static_cast<__int128>(entry.length.num) * lane.pulse.den /
                              (static_cast<__int128>(entry.length.den) * lane.pulse.num);
      const bool cut = pulses > kMostCounted;
      parts.push_back({&lane, placeOf(lane.name), entry.start,
                       cut ? kMostCounted : static_cast<std::int64_t>(pulses), cut, entry.playing, lawOf(entry, lane.name)});
    }
  }
  return parts;
}

}  // namespace

extern "C" {

EMSCRIPTEN_KEEPALIVE Piece* gs_perform(const char* text, std::size_t size, const char* declaration,
                                       std::size_t declarationSize) {
  auto* piece = new Piece;
  std::optional<Capabilities> engine;
  if (declaration != nullptr) {
    auto declared = readCapabilities({declaration, declarationSize});
    if (const auto* error = std::get_if<Error>(&declared)) {
      piece->state = kBadDeclaration;
      piece->json = error->message;
      return piece;
    }
    engine = std::get<Capabilities>(std::move(declared));
  }
  const std::string_view spec(text, size);
  auto result = perform(spec, engine);
  if (auto* refusals = std::get_if<std::vector<Refusal>>(&result)) {
    command::place(spec, *refusals);
    piece->state = kRefused;
    piece->json = command::toJson(*refusals);
    return piece;
  }
  piece->performance = std::get<Performance>(std::move(result));
  piece->json = command::toJson(piece->performance);
  const auto document = std::get<Document>(read(spec));
  piece->lanes = namesOf(document);
  piece->parts = partsOf(piece->performance, document);
  if (!piece->performance.arrangement.empty()) {
    const PlacedPassage& last = piece->performance.arrangement.back();
    piece->length = static_cast<double>(wholeNotes(last.start) + wholeNotes(last.length));
  }
  return piece;
}

EMSCRIPTEN_KEEPALIVE int gs_state(const Piece* piece) { return piece->state; }
EMSCRIPTEN_KEEPALIVE double gs_length(const Piece* piece) { return piece->length; }
EMSCRIPTEN_KEEPALIVE const char* gs_json(const Piece* piece) { return piece->json.data(); }
EMSCRIPTEN_KEEPALIVE std::size_t gs_json_size(const Piece* piece) { return piece->json.size(); }
EMSCRIPTEN_KEEPALIVE const char* gs_lanes(const Piece* piece) { return piece->lanes.data(); }
EMSCRIPTEN_KEEPALIVE std::size_t gs_lanes_size(const Piece* piece) { return piece->lanes.size(); }

// Works out the hits from `from` up to but not at `to`, in order, for gs_hits_data. Gives
// their number, -1 for too many pulses, or -2 for a pulse that cannot be counted.
EMSCRIPTEN_KEEPALIVE int gs_hits(Piece* piece, double from, double to) {
  struct Stretch {
    const Part* part;
    std::int64_t from, to;
  };
  std::vector<Stretch> stretches;
  std::int64_t pulses = 0;
  bool uncounted = false;
  for (const Part& part : piece->parts) {
    const Stretch s{&part, firstFrom(part, from), firstFrom(part, to)};
    if (part.cut && s.to == part.pulses) uncounted = true;
    pulses = std::min(pulses + (s.to - s.from), kMostInABlock + 1);
    if (s.from < s.to) stretches.push_back(s);
  }
  if (uncounted) return -2;
  if (pulses > kMostInABlock) return -1;
  piece->hits.clear();
  for (const Stretch& s : stretches)
    for (std::int64_t p = s.from; p < s.to; ++p)
      if (const auto hit = hitAt(*s.part->lane, p, s.part->playing, s.part->law)) {
        constexpr double kNone = std::numeric_limits<double>::quiet_NaN();
        const PerformedLane& lane = *s.part->lane;
        piece->hits.push_back({timeOf(*s.part, p), static_cast<double>(p), lane.unit ? static_cast<double>(hit->step) : kNone,
                               hit->length ? static_cast<double>(wholeNotes({hit->length->num, hit->length->den})) : kNone,
                               s.part->place, hit->level, lane.voices.empty() ? -1 : hit->voice,
                               hit->dynamic ? static_cast<std::int32_t>(*hit->dynamic) : -1});
      }
  std::stable_sort(piece->hits.begin(), piece->hits.end(), [](const Hit& a, const Hit& b) {
    return a.at != b.at ? a.at < b.at : a.lane < b.lane;
  });
  return static_cast<int>(piece->hits.size());
}
EMSCRIPTEN_KEEPALIVE const Hit* gs_hits_data(const Piece* piece) { return piece->hits.data(); }

EMSCRIPTEN_KEEPALIVE void gs_close(Piece* piece) { delete piece; }

}  // extern "C"
