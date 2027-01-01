// SPDX-License-Identifier: Apache-2.0
//
// The two stages `check` and `perform` share: evaluating a whole document, and
// comparing an evaluated one with a declaration. Internal: no public header
// includes it.
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "groovespec/capabilities.h"
#include "groovespec/document.h"
#include "groovespec/evaluate.h"
#include "groovespec/perform.h"

namespace groovespec::detail {

// An evaluation error, and where the evaluation that met it started (§4.3).
struct LocatedError {
  Error error;
  std::string pointer;
  Position at;
};

// What a document's statements, or those of one passage, are performed from. A document
// with statements has one part, with no passage; one with an arrangement has a part for
// each passage in the order written.
struct Part {
  const Passage* passage;  // null for the document's own statements
  const std::vector<Play>& plays;
  const std::vector<Process>& processes;
  const std::vector<Choice>& choices;
  const std::vector<Law>& laws;
};
std::vector<Part> partsOf(const Document& doc);

struct Later;

struct EvaluatedPart {
  std::optional<EvaluatedMeter> meter;  // the one in force
  std::vector<Hits> lanes;              // every play's lane, in the order of its plays
  std::vector<std::vector<Break>> breaks;    // of each of `lanes`
  std::vector<std::vector<Change>> changes;  // of each of `lanes`, by start
  std::vector<std::vector<Shift>> shifts;    // of each of `lanes`, by time
  std::vector<const Lane*> chosen;           // of each of `lanes`, itself where a choice of voices names it, or null
  std::vector<const Lane*> tuned;            // the same for a choice of steps
  std::vector<std::vector<PerformedLaw>> laws;  // of each of `lanes`, in statement order
  std::vector<std::vector<Later>> then;         // of each of `lanes`: what it changes to, by time
};

// A lane from one of its changes to the next (design §3.5).
struct Later {
  Time at;
  std::int64_t atPulse = 0;  // the lane's first pulse at or after it
  EvaluatedPart part;        // of the lane alone, as if it had been so from the start; without a meter
};

struct EvaluatedDocument {
  std::vector<EvaluatedPart> parts;  // as `partsOf` gives them
  std::vector<PlacedPassage> arrangement;
};

// The names of the types of process, as Process::Type orders them.
constexpr std::array<const char*, 4> kProcessNames = {"break", "construction", "reduction",
                                                      "phase-shift-lock"};

// The kinds of law (design §3.10), as Law::Kind orders them.
constexpr std::array<const char*, 5> kLawNames = {"keep", "voice", "pitch", "length", "dynamic"};

// What a statement can choose, as Choice::Of orders them: the keys of the statements.
constexpr std::array<const char*, 4> kChoiceNames = {"voice", "pitch", "length", "dynamic"};

// The marks (design §3.11), as Dynamic orders them.
constexpr std::array<const char*, 8> kDynamicNames = {"ppp", "pp", "p", "mp", "mf", "f", "ff", "fff"};

// Of what a law of `kind`, which is not `Keep`, draws.
constexpr Choice::Of drawnBy(Law::Kind kind) { return static_cast<Choice::Of>(static_cast<int>(kind) - 1); }
static_assert(drawnBy(Law::Kind::Voice) == Choice::Of::Voice && drawnBy(Law::Kind::Pitch) == Choice::Of::Step &&
              drawnBy(Law::Kind::Length) == Choice::Of::Length && drawnBy(Law::Kind::Dynamic) == Choice::Of::Dynamic);

// How many `lane` lists of what a choice gives by its place in a list.
inline std::size_t listed(const Lane& lane, Choice::Of of) {
  return of == Choice::Of::Voice ? lane.voices.size() : of == Choice::Of::Length ? lane.lengths.size() : of == Choice::Of::Dynamic ? lane.dynamics.size() : 0;
}

// What a law may do when its passage plays again, as Law::Again orders them.
constexpr std::array<const char*, 2> kAgainNames = {"repeat", "redraw"};

// "p/q octave", reduced; empty for any other text, and for parts beyond 64 bits.
std::optional<Pulse> parseUnit(std::string_view text);

// The note `text` names, in semitones from middle C; empty when it names none (§3.9).
std::optional<std::int32_t> parseNote(std::string_view text);

// How many of `lane`'s units its origin lies above `note`, both notes in semitones from middle C; empty where the
// lane has no origin, that is no whole number, or 64 bits do not hold it (§3.9).
std::optional<std::int64_t> unitsAbove(const Tuning& lane, std::int32_t note);

// The shortest period of `hits` with `changes`, each as long as its onsets, and the hits that
// each of `laws` concerns.
std::int64_t shortestPeriod(const Hits& hits, const std::vector<Change>& changes,
                            const std::vector<PerformedLaw>& laws);

// The document, or the first error in §4's order: the document's meter; each part, its
// own meter, then each play's pattern, its accents and its lane's period, then its
// choices and laws together, then its processes, and then each lane that changes, as it is from each
// change on; each named
// pattern in the order written; then each entry's length, and then
// the laws a grid gives the entries.
std::variant<EvaluatedDocument, LocatedError> evaluateDocument(const Document& doc,
                                                               Evaluator& evaluator);

// Everything `caps` lacks, in §4.1's order. `evaluated` and `evaluator` are what
// evaluateDocument gave and used, so nothing is evaluated again.
std::vector<Missing> missingFrom(const Document& doc, const Capabilities& caps,
                                 const EvaluatedDocument& evaluated, const Evaluator& evaluator);

}  // namespace groovespec::detail
