// SPDX-License-Identifier: Apache-2.0
//
// Performing a document: JSON text becomes each lane's pulse, hits and accents, or a
// list of refusals, each located in the document (design §4.3).
//
// `perform` works in this order, and each stage runs only when the one before
// refused nothing. First it reads the text (§4.2): the problems of a refused
// read, in the order `read` returns them. Then it evaluates, and the first
// error met ends it with that one refusal: the meter; each `play` in statement order,
// its pattern, then its accent, then what it changes to, then the lane's own period; then each `voice`, `pitch` and `law`; passage by passage where
// there is an arrangement, and each lane that changes as it is from each change on; each named pattern in the order the names are written; and
// each entry's length. Then, only when `capabilities` is
// given, it checks the document (§4.1) and returns every missing capability.
// Otherwise it returns the performance. Each named pattern is evaluated once in the whole
// call, and `limits` bounds the work of the whole call, so a document from a stranger
// cannot hold the caller for long.
//
// `perform` allocates, in proportion to the period, and must not run on an
// audio thread. Defined in the groovespec_json library.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "groovespec/capabilities.h"
#include "groovespec/document.h"
#include "groovespec/evaluate.h"

namespace groovespec {

// A stretch in which a lane is silent: the last `length` of every `every`, counting from
// the lane's pulse 0 (design §3.4).
struct Break {
  Time every, length;  // in whole notes
  // The same in whole numbers: pulse p is silent when p * step modulo cycle is `from`
  // or more.
  std::int64_t step = 1, cycle = 1, from = 1;
};

// A construction or a reduction of a lane (design §3.4): when each of its hits comes, or
// goes. At any time the change that started last decides, and before any has the first.
struct Change {
  enum class Type { Construction, Reduction };
  Type type = Type::Construction;
  Time start;
  std::vector<Time> at;  // for each of the lane's onsets
  // The same in the lane's pulses: the first pulse at or after each time.
  std::int64_t startPulse = 0;
  std::vector<std::int64_t> atPulse;
};

// A moment at which the offset of a lane changes (design §3.4). From then on, its pulse p
// plays what its pulse p - offset would without the shift.
struct Shift {
  Time at;
  std::int64_t offset = 0;
  std::int64_t atPulse = 0;  // the lane's first pulse at or after `at`
};

// How the chance of a law moves (design §3.10), from its `keep` at `from` to `to` at `until`, in a straight line.
struct Moving {
  Chance to;         // reduced
  Time from, until;  // in whole notes, from where the lane's pulses count
  // The same in whole numbers: pulse p is (p * step - start) / length of the way.
  std::int64_t step = 1, start = 0, length = 1;
};

// A law of a lane (design §3.10). A draw that `key` and a hit's pulse decide says whether the hit
// sounds, or which voice, step, length or dynamic it takes; `hitAt` makes it.
struct PerformedLaw {
  Law::Kind kind = Law::Kind::Keep;
  Chance keep = {};                             // of `Keep`, reduced
  std::optional<Moving> moving = {};            // of `Keep`, where its chance moves
  std::vector<Weight> weights = {};             // of every other kind: those above 0, in the order they are counted
  std::vector<std::int64_t> upTo = {};          // each of `weights` added to those before it
  std::optional<std::vector<std::int64_t>> in = {};  // of `Keep`: those of the lane's onsets it concerns; empty for every one
  std::optional<std::int64_t> loop = {};  // after how many of the lane's pulses its draws come round, if they do
  std::optional<Law::Again> again = {};   // in a passage alone
  std::uint64_t key = 0;
};

// A law's key as 16 hexadecimal digits, as a result gives it (design §4.3).
std::string keyText(std::uint64_t key);

struct ChangedLane;

// All that a lane plays: its hits over one period, and beside them what processes, laws and changes do to them.
// Ask `heard` or `hitAt` what sounds at a pulse, since they take all of it into account.
struct PerformedLane {
  std::string name;
  Pulse pulse;                         // the length of one pulse, reduced
  std::optional<std::string> stratum;  // "low", "mid" or "high", when stated
  // Over the period as written (§3.5), which may be longer than the rhythm;
  // `reduce` of the lane gives the shortest.
  Hits hits;
  std::vector<Break> breaks = {};    // in statement order; `hits` is as if there were none
  std::vector<Change> changes = {};  // by `start`; `hits` is as if there were none
  std::vector<Shift> shifts = {};    // by `at`; `hits` and `changes` are as if there were none
  // The names of its voices, which `hits.voices` counts in. Empty when no `voice` statement and no law for
  // voices names the lane, though the document names voices for it (design §3.8). Where a law draws them, `hits.voices` is empty.
  std::vector<std::string> voices = {};
  // How far apart the steps of `hits.steps` are, a fraction of an octave, reduced. Empty when no
  // `pitch` statement and no law for steps names the lane (design §3.9). Where a law draws them, `hits.steps` is empty.
  std::optional<Pulse> unit = {};
  std::vector<PerformedLaw> laws = {};  // in statement order; `hits` is as if there were none
  // The note at step 0, in semitones from middle C (design §3.9); `noteName` names it. A lane with one has its `unit`, and
  // unless a law draws them its `hits.steps`, whether or not anything chooses among them.
  std::optional<std::int32_t> origin = {};
  // The lengths and the dynamics the lane lists (design §3.11), which `hits.lengths` and `hits.dynamics` count in, one
  // for each hit whether or not anything chooses. Where a law draws them those are empty.
  std::vector<Pulse> lengths = {};
  std::vector<Dynamic> dynamics = {};
  // What the lane changes to, by time (design §3.5). All of the above is the lane as it starts.
  std::vector<ChangedLane> then = {};
};

// A lane from one of its changes to the next, or to its end: the whole of it, as if it had been so
// from pulse 0. Its own `then` is empty.
struct ChangedLane {
  Time at;                  // in whole notes from where the lane's pulses count
  std::int64_t atPulse = 0;  // the lane's first pulse at or after `at`
  PerformedLane lane;
};

// What is heard at one pulse of a lane.
struct Sounding {
  std::int32_t level = 0;  // as in Hits: 1 for the strongest accent, 0 for none
  std::int32_t voice = 0;  // as in Hits; 0, the first, when nothing chooses
  std::int64_t step = 0;   // as in Hits; 0, the lane's own sound, when nothing chooses
  // How long it lasts, in whole notes, unless the next hit of its lane that sounds, or the end of the piece, comes sooner.
  // Empty for a lane that lists no lengths.
  std::optional<Pulse> length = {};
  std::optional<Dynamic> dynamic = {};  // empty for a lane that lists none
};

// What sounds at pulse `pulse`, 0 or later, of `lane`, and empty when nothing does (design
// §3.4, §3.8 to §3.11). `playing` is that of the entry being played: only a law that redraws asks it. `law` is the one that a grid gives the
// lane in that entry, if any: `lawOf` finds it. As `heard`, which gives its level alone, it allocates nothing and takes no lock.
std::optional<Sounding> hitAt(const PerformedLane& lane, std::int64_t pulse, std::int64_t playing = 0,
                              const PerformedLaw* law = nullptr);

// The accent level at which pulse `pulse`, 0 or later, of `lane` sounds, 0 for a hit that is
// not accented, and empty when it does not sound (design §3.4, §3.10). Pulses count on past the
// lane's period. It allocates nothing and takes no lock, and its time grows only with the
// number of breaks and the logarithm of the numbers of hits, changes, shifts and weights: a law's draw is found at once, however far on.
std::optional<std::int32_t> heard(const PerformedLane& lane, std::int64_t pulse, std::int64_t playing = 0,
                                  const PerformedLaw* law = nullptr);

// Whether pulse `pulse` of `lane` sounds, at any level: see `heard`.
bool sounds(const PerformedLane& lane, std::int64_t pulse, std::int64_t playing = 0,
            const PerformedLaw* law = nullptr);

// The same lane over the shortest period after which its hits, their levels, voices, steps,
// lengths, dynamics and times of change, and which of them its laws concern, all repeat (design §4.1). What a law draws
// does not repeat, and is the same for the lane this gives. An engine that fills a fixed number of steps
// fills them from this. Allocates, in proportion to the period; not for an audio thread.
PerformedLane reduce(const PerformedLane& lane);

// One passage of an arrangement: what it plays, over and over from pulse 0, wherever an
// entry plays it.
struct PerformedPassage {
  std::string name;
  std::vector<PerformedLane> lanes;     // only those it plays, in the order of `ensemble.lanes`
  std::optional<EvaluatedMeter> meter;  // the one in force in it, if any
};

// The law that a cell of a grid gives a lane in one entry (design §3.10).
struct GivenLaw {
  std::string lane;
  PerformedLaw law;
};

// One section of an arrangement: an entry, or one playing of an entry that has `times` (design §3.7).
struct PlacedPassage {
  std::string passage;
  Time start, length;  // in whole notes; it ends where the next one starts
  std::int64_t playing = 0;  // how many entries before it name the same passage (design §3.10)
  std::vector<GivenLaw> laws = {};  // those a grid gives, of lanes the passage plays, in the order of `ensemble.lanes`
};

// The law that a grid gives the lane named `lane` in `entry`, or null. It points into `entry`. It allocates nothing.
const PerformedLaw* lawOf(const PlacedPassage& entry, std::string_view lane);

// A document with statements gives `lanes`, and `meter` if it has one. One with an
// arrangement gives `passages` and `arrangement`, which is empty otherwise.
struct Performance {
  // Every declared lane, in the order `ensemble.lanes` writes them, each with the
  // hits of its one `play`: the reader refuses a lane no `play` names (unsupported)
  // and two `play`s for one lane (malformed), so no declared lane is missing and
  // none appears twice. The order is for display and does not change the rhythm.
  std::vector<PerformedLane> lanes;
  std::optional<EvaluatedMeter> meter;  // when the document has one
  std::vector<PerformedPassage> passages;  // every one, in the order written
  std::vector<PlacedPassage> arrangement;
};

// One reason why a document is not performed, and where in its text that is.
struct Refusal {
  // "malformed", "unsupported", "invalid-argument", "unknown-name",
  // "circular-name", "passage-length", "period-too-long", "too-much-work" or
  // "missing-capability" (§4.3).
  std::string kind;
  // RFC 6901. Absent for text that is not JSON and for missing-capability.
  std::optional<std::string> pointer;
  std::size_t line = 0, column = 0;  // of the value refused; 0 for missing-capability
  std::string construct;             // unsupported: the reserved name
  std::string name;     // unknown-name, circular-name; passage-length; missing-capability
  std::string passage;  // missing-capability, for a statement of a passage
  std::optional<std::size_t> statement;  // missing-capability; absent for lanes and arrangement
  std::string lane;                      // missing-capability; empty for the same; passage-length
  std::string unsupported;               // missing-capability
  std::int64_t needs = 0, limit = 0;     // period-too-long, too-much-work, missing-capability
  std::string reason;                    // for a person, on its own; never compared
};

// What the document in `json` plays, or every reason why it does not that the stage it failed at gives. With `capabilities`, what
// that engine cannot play is refused as well. `limits` bounds the work. It throws nothing.
// `seed`, from 0 to 9007199254740991, takes the place of the document's own. It does not stand in for
// one: a document with a law and no seed is malformed.
std::variant<Performance, std::vector<Refusal>> perform(
    std::string_view json, const std::optional<Capabilities>& capabilities = {},
    Limits limits = {}, std::optional<std::int64_t> seed = {});

// One hit of a lane, with its time in the arrangement.
struct TimedHit {
  Time at;             // in whole notes from the start of the arrangement
  std::int32_t level;  // as in Hits: 1 for the strongest accent, 0 for none
  std::int32_t voice = 0;  // as in Hits; 0, the first, when nothing chooses
  std::int64_t step = 0;   // as in Hits; 0, the lane's own sound, when nothing chooses
  std::optional<Pulse> length = {};     // as in Sounding: it is not cut where the next hit comes sooner
  std::optional<Dynamic> dynamic = {};  // as in Sounding
};

// Every hit of `lane` that sounds while `entry` plays, in order. `lane` is one of the lanes of the
// passage `entry` names, both as `perform` gave them. An arrangement can last far
// longer than its text suggests, so more pulses than `limits.maxWork`, silent ones
// included, is `TooMuchWork`,
// found before any memory is allocated; a time whose working
// 64 bits do not hold is `PeriodTooLong`. With a `maxWork` of `INT64_MAX` the caller must be able to
// hold them all.
// Allocates, in proportion to the hits; not for an audio thread.
Result<std::vector<TimedHit>> hitsOf(const PlacedPassage& entry, const PerformedLane& lane,
                                     Limits limits = {});

}  // namespace groovespec
