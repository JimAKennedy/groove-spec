// SPDX-License-Identifier: Apache-2.0
//
// An engine for drums alone: one sound for each lane, in audio samples. It is the least that an
// engine needs, and engine.cpp is the same with voices, tuning and a file at the end.
//
//   drums SPEC...   plays each spec ahead and then live, and says how many hits each way gave
// region:include
#include <groovespec/capabilities.h>
#include <groovespec/perform.h>
// endregion:include

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace {

// region:declare
std::string_view declaration() {
  return R"({"capabilitiesVersion": 3,
 "operators": ["euclid", "residue", "cells", "fixed", "union", "intersect",
               "complement", "rotate", "ref"],
 "accentLevels": 3,
 "processes": ["break", "construction", "reduction", "phase-shift-lock"],
 "arrangement": true,
 "maxLanes": 16,
 "maxPeriod": 4096}
)";
}
// endregion:declare

struct Hit {
  std::int64_t sample;
  std::int32_t level;  // 1 for the strongest accent, higher for weaker ones, 0 for none
};
bool operator==(const Hit& a, const Hit& b) { return a.sample == b.sample && a.level == b.level; }

// region:samples
// At 48000 samples a second and 120 quarter notes a minute.
constexpr std::int64_t kSamplesPerWhole = 96000;

std::int64_t sampleOf(groovespec::Time time) { return time.num * kSamplesPerWhole / time.den; }
// endregion:samples

// region:ahead
groovespec::Result<std::vector<Hit>> playAhead(const groovespec::PerformedLane& lane,
                                               const groovespec::PlacedPassage& entry) {
  const auto hits = groovespec::hitsOf(entry, lane);
  if (const auto* error = std::get_if<groovespec::Error>(&hits)) return *error;
  std::vector<Hit> out;
  for (const groovespec::TimedHit& hit : std::get<std::vector<groovespec::TimedHit>>(hits))
    out.push_back({sampleOf(hit.at), hit.level});
  return out;
}
// endregion:ahead

// region:live
// One lane, playing one entry.
struct Playing {
  const groovespec::PerformedLane* lane;
  groovespec::Time start;  // when the entry starts
  std::int64_t end;        // the sample at which it ends
  std::int64_t pulse = 0;  // the next one, counted from the entry's start
};

// Plays what falls before sample `until`, from inside the audio callback.
template <class Play>
void playLive(Playing& p, std::int64_t until, Play play) {
  for (;; ++p.pulse) {
    // The start and the pulses before this one, added as fractions and rounded once.
    const auto [num, den] = p.lane->pulse;
    const std::int64_t sample =
        sampleOf({p.start.num * den + p.pulse * num * p.start.den, p.start.den * den});
    if (sample >= until || sample >= p.end) return;
    if (const auto level = groovespec::heard(*p.lane, p.pulse)) play(sample, *level);
  }
}
// endregion:live

// Whether both ways give the same hits of a lane, which are counted.
bool same(const groovespec::PerformedLane& lane, const groovespec::PlacedPassage& entry,
          std::size_t& count) {
  const auto listed = playAhead(lane, entry);
  if (std::holds_alternative<groovespec::Error>(listed)) return false;
  const auto& ahead = std::get<std::vector<Hit>>(listed);
  std::vector<Hit> live;
  const auto [start, length] = std::pair(entry.start, entry.length);
  const std::int64_t end =
      sampleOf({start.num * length.den + length.num * start.den, start.den * length.den});
  Playing playing{&lane, entry.start, end};
  for (std::int64_t until = sampleOf(start); until < end + 512; until += 512)
    playLive(playing, until, [&](std::int64_t sample, std::int32_t level) { live.push_back({sample, level}); });
  count += live.size();
  return live == ahead;
}

int playFile(const std::string& name) {
  std::ifstream in(name, std::ios::binary);
  const std::string json{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
  // region:read
  // The declaration is the engine's own, so it always reads.
  const auto engine = std::get<groovespec::Capabilities>(groovespec::readCapabilities(declaration()));

  const auto result = groovespec::perform(json, engine);
  if (const auto* refusals = std::get_if<std::vector<groovespec::Refusal>>(&result)) {
    for (const groovespec::Refusal& r : *refusals) {
      std::cout << name << ":";
      // What this engine lacks has no place in the text; what is wrong with the spec has.
      if (r.line != 0) std::cout << r.line << ":" << r.column << ":";
      std::cout << " " << r.reason << "\n";
    }
    return 1;
  }
  const auto& piece = std::get<groovespec::Performance>(result);
  // endregion:read
  std::size_t count = 0;
  bool right = true;
  const auto play = [&](const groovespec::PerformedLane& lane,
                        const groovespec::PlacedPassage& entry) {
    right = same(lane, entry, count) && right;
  };
  // region:piece
  // A groove that loops has only `lanes`. This plays 64 pulses of each, from the start.
  for (const groovespec::PerformedLane& lane : piece.lanes) {
    const groovespec::Time length{64 * lane.pulse.num, lane.pulse.den};
    play(lane, groovespec::PlacedPassage{"", {0, 1}, length});
  }
  // A piece has entries, each of which plays the lanes of one passage.
  for (const groovespec::PlacedPassage& entry : piece.arrangement)
    for (const groovespec::PerformedPassage& passage : piece.passages)
      if (passage.name == entry.passage)
        for (const groovespec::PerformedLane& lane : passage.lanes) play(lane, entry);
  // endregion:piece
  std::cout << name << ": " << count << (right ? " hits\n" : " hits, and ahead and live differ\n");
  return right ? 0 : 2;
}

}  // namespace

int main(int argc, char** argv) {
  int worst = argc > 1 ? 0 : 2;
  for (int i = 1; i < argc; ++i) worst = std::max(worst, playFile(argv[i]));
  return worst;
}
