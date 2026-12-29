// SPDX-License-Identifier: Apache-2.0
//
// An engine's capability declaration, and the check of a read document against
// it (design §4.1). Reading and checking allocate, and must not run on an audio
// thread. Defined in the groovespec_json library.
//
// `check` does its work in this order. First it evaluates the document as `perform`
// does, each name once, and returns the first evaluation error unchanged:
// a document that does not evaluate is not a capability problem. The
// evaluator's `Limits` are not the engine's `maxPeriod`, which applies only to
// played lanes. Then it lists everything missing: first `lanes`, when the
// document declares more lanes than `maxLanes`; then `arrangement`, or if the engine performs one, `passages`
// and `entries`, when the document has more than it holds; then, passage by
// passage where there is an arrangement, the statements in order: for a process,
// `process` when `processes` lacks its type; for a `voice`, each operator of its `where`, and then
// `voices` when its lane names more than `maxVoices`; for a `pitch`, its operators likewise, and then
// `pitch`, or `pitch-unit` and `pitch-range`, unless its lane has an origin; for a `play`, each operator the statement uses that `operators` lacks,
// once, in the order first met reading depth-first and left to right through
// the pattern, then the accent, and then what it changes to (a `ref` counts as the operator `ref` and is
// then read as its target); then `accent`, `accent-levels`, `pulse`, and
// `period` and `changes`; and then, for a lane that has an origin, `pitch-origin`, or `pitch-unit` and `pitch-range`, and for one that lists them `lengths` and `dynamics`. The period
// is the shortest after which the lane repeats, hits, accents, voices, steps and what a law concerns together, as
// `reduce(const PerformedLane&)` finds it, and of a lane that changes the longest of its stretches'.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "groovespec/document.h"
#include "groovespec/evaluate.h"

namespace groovespec {

// What an engine can tune (design §3.9): by which units, and from which step to which.
struct Tunable {
  std::vector<Pulse> units;  // each a fraction of an octave
  std::int64_t low = 0, high = 0;  // the least and the greatest there are, for no limit
  bool anyUnit = false;      // whether it needs no list of them
  // The lowest and the highest note it plays, in semitones from middle C. Empty: no lane that has an origin.
  std::optional<std::pair<std::int32_t, std::int32_t>> notes = {};
};

// What an engine can play, as its declaration says (design §4.1).
struct Capabilities {
  std::set<std::string> operators;           // the §3.1 names it performs
  bool accent = true;
  std::int64_t accentLevels = 1;  // how many levels it renders, when `accent`
  bool arrangement = false;       // whether it performs a document with an arrangement
  std::set<std::string> processes = {};  // the §3.4 types it performs
  std::optional<std::int64_t> maxLanes;
  std::optional<std::int64_t> maxPeriod;     // pulses per cycle
  // The most of an arrangement it holds, when `arrangement`. A passage no entry names counts.
  std::optional<std::int64_t> maxPassages = {}, maxEntries = {};
  std::optional<std::vector<Pulse>> pulses;  // absent: any
  std::int64_t maxVoices = 1;                // the most voices of one lane it holds
  std::optional<Tunable> pitch = {};         // absent: it tunes nothing
  bool lengths = false;                      // whether it plays a note for the length it has
  bool dynamics = false;                     // whether it plays a note at the mark it has
  std::set<std::string> laws = {};           // the kinds of law of §3.10 it performs
  std::int64_t maxChanges = 0;               // how many times one lane may change as it plays (§3.5)
  bool movingKeep = false;                   // whether it performs a chance that moves (§3.10)
  bool grid = false;                         // whether it performs a grid of chances (§3.10)
};

// One thing that a document needs and an engine lacks.
struct Missing {
  std::optional<std::size_t> statement;  // absent for "lanes", "arrangement",
                                         // "passages" and "entries"
  std::string lane;                      // empty for the same, and for a break
  std::string unsupported;               // "operator", "accent", "accent-levels",
                                         // "lanes", "arrangement", "passages", "entries",
                                         // "period", "changes", "pulse", "process", "voices",
                                         // "pitch", "pitch-origin", "pitch-unit", "pitch-range", "lengths", "dynamics", "law"
  std::string name;                      // the operator, process or kind of law, or the pulse as "p/q",
                                         // or the unit as "p/q octave"
  std::int64_t needs = 0, limit = 0;     // "lanes", "passages", "entries", "accent-levels",
                                         // "voices", "period", "changes" and "pitch-range"; 0 otherwise
  std::string passage = {};  // the statement's, under an arrangement; else empty
};

inline bool operator==(const Missing& a, const Missing& b) {
  return a.statement == b.statement && a.lane == b.lane && a.unsupported == b.unsupported &&
         a.name == b.name && a.needs == b.needs && a.limit == b.limit && a.passage == b.passage;
}
inline bool operator!=(const Missing& a, const Missing& b) { return !(a == b); }

// What is missing in one sentence for a person, naming the lane and the numbers:
// "lane 'b2' needs a period of 77 pulses; this engine's limit is 64".
std::string describe(const Missing& missing);

// Everything that `document` needs and an engine with `capabilities` lacks, in the order given at the top. Empty when the engine
// can play it.
Result<std::vector<Missing>> check(const Document& document, const Capabilities& capabilities,
                                   Limits limits = {});

// Reads a declaration from JSON. What is wrong with one is an `InvalidArgument`, with the JSON
// Pointer of the fault in its message.
Result<Capabilities> readCapabilities(std::string_view json);

}  // namespace groovespec
