// SPDX-License-Identifier: Apache-2.0
//
// Reading a document: the types a reader returns and the problems it reports.
// Reading checks shape only and does not evaluate. Whether an operator's
// arguments are legal, and whether a `ref` names a pattern that exists, is
// decided by `evaluate`, so there is one place that decides what an
// operator accepts. Reading allocates; it must not run on an audio thread.
//
// Reading stops at the first malformed fault, so a refused document holds that
// one problem. The first fault is the first in this order: the text as JSON; the
// root is an object; `schemaVersion`; the root's keys; the presence of
// `ensemble`, and of `statements` or of `passages` and `arrangement`; then `title`, `comment`, `seed`, `ensemble`,
// `patterns`, `meter`, and `statements` or `passages` and `arrangement`, whatever order
// they are written in. Within every other object: its keys in the
// order written, each allowed there; then the keys it requires; then its values
// in the order written. An expression is read as the language design's §4.2
// orders it.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "groovespec/pattern.h"
#include "groovespec/pulse.h"

namespace groovespec {

// A pulse as a document writes it: "1/16".
std::string toString(const Pulse&);

// Where a value starts in the text, counting from 1; 0 when unknown, as in a
// Document built in code.
struct Position {
  std::size_t line = 0, column = 0;
};

// How a lane is tuned (design §3.9): the steps from `low` to `high`, each `unit` of an octave
// from the next, round step 0, which is the drum's own sound or, where there is one, the note `origin`.
struct Tuning {
  Pulse unit;  // a fraction of an octave, reduced
  std::int64_t low = 0, high = 0;
  std::optional<std::int32_t> origin = {};  // in semitones from middle C, -48 to 71
};

// The name of a note that `Tuning::origin` can hold, as a result gives it: "C#3", never "Db3".
std::string noteName(std::int32_t semitones);

// The marks of loudness (design §3.11), the softest first.
enum class Dynamic { ppp, pp, p, mp, mf, f, ff, fff };

// A mark as a document writes it: "mf".
std::string toString(Dynamic dynamic);

// One lane of the ensemble, as it is declared.
struct Lane {
  std::string name;
  Pulse pulse;
  std::optional<std::string> stratum;  // "low", "mid" or "high"
  std::optional<std::string> comment = {};  // for whoever reads it; it changes nothing
  std::vector<std::string> voices = {};     // all different; the first is its ordinary sound
  std::optional<Tuning> tuning = {};
  std::vector<Pulse> lengths = {};    // how long its notes last (design §3.11), fractions of a whole note, reduced, all different; the first is its ordinary one
  std::vector<Dynamic> dynamics = {};  // how loud they are, likewise
};

// One item of a play's `accent`: a pattern, or the name of a level of the meter.
struct Accent {
  std::optional<Pattern> pattern;  // empty when the item names a level
  std::string level = {};          // the level's name; empty when it is a pattern
  Position at = {};
};

// What a statement changes to as it plays (design §3.5, §3.9): from the start of bar `bar`, its pattern or its scale is
// this one, as if it had been so from the start.
struct Then {
  std::int64_t bar = 1;  // from 1, and above that of the one before
  Pattern pattern;
  Position at = {};  // of the pattern
  std::optional<std::int32_t> origin = {};  // of a scale: the note it is counted from; empty for that of its statement
};

// One `play` statement. A lane is played when a `play` names it.
struct Play {
  std::size_t statement;  // index in "statements"
  std::string lane;
  Pattern pattern;
  // Strongest first; empty when the play has no `accent`. One pattern written alone
  // and a list holding only it mean the same and are located differently.
  std::vector<Accent> accents;
  bool accentIsList = false;
  Position at = {}, patternAt = {};  // of the play and its pattern
  std::vector<Then> then = {};       // the patterns it changes to
};

// One `process` statement (design §3.4). Its bars count from the start of what holds the
// statement and are those of the meter in force there.
struct Process {
  enum class Type { Break, Construction, Reduction, PhaseShiftLock };
  std::size_t statement = 0;  // index in "statements"
  Type type = Type::Break;
  std::vector<std::string> lanes = {};  // all different, in the order written; one but for a break
  std::int64_t every = 2, length = 1;  // of a break, in bars; `length` is the less
  // Of the others, in bars. On one lane, no two shifts overlap, and no two of the rest.
  std::int64_t from = 0, to = 1;
  std::int64_t offset = 0;  // of a shift, in the lane's pulses; positive is later
  Position at = {};
};

// One `voice`, `pitch`, `length` or `dynamic` statement (design §3.8, §3.9, §3.11): what each hit of its lane
// takes. A step is itself, and any other is its place in the lane's list, from 0.
struct Choice {
  enum class Of { Voice, Step, Length, Dynamic };
  struct Place {  // one item of `where`
    std::int64_t use = 0;
    Accent in = {};
  };
  Of of = Of::Voice;
  std::size_t statement = 0;  // index in "statements"
  std::string lane = {};
  // One of the two is empty: hits take `cycle` in turn, or the first of `where` that holds
  // them, and `otherwise` when none does.
  std::vector<std::int64_t> cycle = {};
  std::vector<Place> where = {};
  std::int64_t otherwise = 0;
  Position at = {};
  // Of a step alone (design §3.9): the scale whose members the numbers above then count, 0 the
  // lowest at step 0 or above it.
  std::optional<Pattern> from = {};
  Position fromAt = {};
  std::vector<Then> then = {};  // the scales it changes to, whose members the numbers count from then on
  // The note that `from` and `then` are counted from (design §3.9), as a Tuning has its own; empty for that of the lane.
  std::optional<std::int32_t> origin = {};
};

// How likely something is: `num` times in `den`, reduced, from 0/1 to 1/1.
struct Chance {
  std::int64_t num = 1, den = 1;  // den at most 2147483647
};

// How often a law draws a voice, a step, a length or a dynamic: `weight` times in the sum of its law's weights.
struct Weight {
  std::int64_t of = 0;  // as a Choice gives it: a step, or a place in the lane's list
  std::int64_t weight = 0;
};

// A weight of every step that a pattern of steps contains (design §3.10).
struct WeightPlace {
  std::int64_t weight = 0;
  Pattern in;
  Position at = {};
  std::optional<std::int32_t> origin = {};  // the note it is counted from; empty for that of its law
};

// Bars `from` to `to` after the start, with `from` at least 0 and below `to`.
struct Span {
  std::int64_t from = 0, to = 1;
};

// One `law` statement (design §3.10): what is drawn for its lane.
struct Law {
  enum class Kind { Keep, Voice, Pitch, Length, Dynamic };
  enum class Again { Repeat, Redraw };
  Kind kind = Kind::Keep;
  std::size_t statement = 0;  // index in "statements"
  std::string lane = {};
  // Of `Keep` alone.
  Chance keep = {};               // how likely each hit it concerns is to sound
  std::optional<Accent> in = {};  // the hits it concerns; every one when empty
  // Of every other kind, each at most once, by `of`, or in the order written where there is a
  // `from`. Together from 1 to 2147483647.
  std::vector<Weight> weights = {};
  std::optional<std::int64_t> loop = {};  // how many bars are drawn and played round, at least 1; empty for no loop
  std::optional<Again> again = {};  // what it does when its passage plays again; empty at the root, and there alone
  Position at = {};
  // Of `Pitch` alone.
  std::optional<Pattern> from = {};  // the scale whose members `weights` then count, as a Choice's
  Position fromAt = {};
  bool any = false;  // every member of `from`, or every step without one, alike; `weights` is then empty
  std::string like = {};  // the passage whose name goes into the draws; empty for its own
  std::vector<Then> then = {};  // of `Pitch` alone, as a Choice's
  // Of `Keep` alone, both or neither: what the chance moves to, and the bars it moves over.
  std::optional<Chance> to = {};
  std::optional<Span> span = {};
  // Of `Pitch` alone, in place of `weights` and `any`: each step that may be drawn has the weight of the first of
  // these that contains it, or else `otherwise`. Empty where the weights are not given so.
  std::vector<WeightPlace> where = {};
  std::int64_t otherwise = 0;
  std::optional<std::int32_t> origin = {};  // of `Pitch` alone, as a Choice's, and for `where` too
};

// Chances by lane and by section of the arrangement (design §3.10), each a law with `Keep`. A section is one playing of an entry.
struct Grid {
  struct Cell {
    Chance keep = {};
    std::optional<Chance> to = {};  // what it moves to over the whole section, if it moves
  };
  struct Row {
    std::string lane;
    std::vector<std::optional<Cell>> cells;  // of each section; empty where the lane is as its passage has it
  };
  std::vector<Row> rows;  // in the order written, one at most for each lane
  Law::Again again = Law::Again::Repeat;
  Position at = {};
};

// One level of a meter: its name, and the pulses that it holds.
struct MeterLevel {
  std::string name;
  Pattern pattern;  // counted in the meter's pulse
  Position at = {};
};

// A meter as its levels, strongest first. A short form reads as the levels it stands
// for (design §3.6).
struct Meter {
  Pulse pulse;
  std::vector<MeterLevel> levels;  // names all different, "bar" among them
  bool shortForm = false;          // written "4/4" or as groups, so no level has a place
  Position at = {};
};

// A named part of an arrangement (design §3.7).
struct Passage {
  std::string name;
  std::optional<Meter> meter;  // its own; empty when the document's is in force
  std::vector<Play> plays;     // in statement order, at most one for each lane
  std::vector<Process> processes = {};  // in statement order
  Position at = {};
  std::optional<std::string> comment = {};  // as a lane's
  std::vector<Choice> choices = {};  // in statement order, at most one of each kind for each lane
  std::vector<Law> laws = {};        // likewise
};

// One entry of an arrangement: a passage, for `count` bars, or for `count` pulses of
// the lane `of`, or for `length` in whole notes; and as many times over as `times` says,
// each a section of its own (design §3.7).
struct Entry {
  std::string passage;
  std::int64_t count = 1;
  std::string of = {};  // empty when the count is of bars
  Position at = {};
  std::optional<Pulse> length = {};  // where there is one, `count` and `of` say nothing
  std::int64_t times = 1;
};

// A spec as it was written, with its parts in the order of the text. It has `plays`, or it has `passages` and an `arrangement` that is not empty.
struct Document {
  std::int64_t version = 1;                 // `schemaVersion`: 1 to 9
  std::optional<std::string> title, comment;  // for whoever reads it; they change nothing
  std::optional<std::int64_t> seed;         // of its laws, 0 to 9007199254740991; there when it has any
  std::optional<Meter> meter;
  std::vector<Lane> lanes;                  // in the order written
  PatternTable patterns;                    // sorted by name
  // Every key of `patterns` exactly once, in the order written; `check` evaluates
  // only the names listed here.
  std::vector<std::string> patternOrder;
  std::vector<Position> patternsAt;         // of each name's pattern, as patternOrder
  std::vector<Play> plays;                  // in the order written
  std::vector<Process> processes;           // in the order written
  std::vector<Choice> choices;              // in the order written
  std::vector<Law> laws;                    // in the order written, at most one of each kind for each lane
  std::vector<Passage> passages;   // in the order written
  std::vector<Entry> arrangement;  // empty for a document with statements
  std::optional<Grid> grid;        // only beside an arrangement
};

// One reason why a text cannot be read as a document, and where it is.
struct Problem {
  enum class Kind { Malformed, Unsupported };
  Kind kind = Kind::Malformed;
  // RFC 6901 JSON Pointer, "" for the root; empty (nullopt) only for text that
  // is not JSON.
  std::optional<std::string> pointer;
  std::size_t line = 0, column = 0;  // 1-based; 0 when unknown
  std::string construct;             // Unsupported: the reserved name
  std::string reason;                // for a person; not compared by tests
};

// A document, or the reasons it cannot be read: one Malformed problem, or the
// reserved constructs it holds. Reading checks shape only; it does not evaluate.
// Defined in the groovespec_json library.
std::variant<Document, std::vector<Problem>> read(std::string_view json);

}  // namespace groovespec
