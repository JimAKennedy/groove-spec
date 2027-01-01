---
class: generated
---

<!-- Made by tools/make_reference.py. Change what it is made from, and run that. -->

# The C++ interface

Every public type and function, in the words of the headers in [`include/groovespec/`](../../include/groovespec). [Your own engine](../guide/12-your-own-engine.md) shows how they are used together, and most engines need `perform.h` and `capabilities.h` alone.

## `perform.h`

Performing a document: JSON text becomes each lane's pulse, hits and accents, or a list of refusals, each located in the document (design [§4.3](../language-design.md#43-performing-a-document)).

`perform` works in this order, and each stage runs only when the one before refused nothing. First it reads the text ([§4.2](../language-design.md#42-reading-a-document)): the problems of a refused read, in the order `read` returns them. Then it evaluates, and the first error met ends it with that one refusal: the meter; each `play` in statement order, its pattern, then its accent, then what it changes to, then the lane's own period; then each `voice`, `pitch` and `law`; passage by passage where there is an arrangement, and each lane that changes as it is from each change on; each named pattern in the order the names are written; and each entry's length. Then, only when `capabilities` is given, it checks the document ([§4.1](../language-design.md#41-capabilities)) and returns every missing capability. Otherwise it returns the performance. Each named pattern is evaluated once in the whole call, and `limits` bounds the work of the whole call, so a document from a stranger cannot hold the caller for long.

`perform` allocates, in proportion to the period, and must not run on an audio thread. Defined in the groovespec\_json library.

### `Break`

A stretch in which a lane is silent: the last `length` of every `every`, counting from the lane's pulse 0 (design [§3.4](../language-design.md#34-processes-version-3)).

```cpp
struct Break {
  Time every, length;  // in whole notes
  // The same in whole numbers: pulse p is silent when p * step modulo cycle is `from`
  // or more.
  std::int64_t step = 1, cycle = 1, from = 1;
};
```

### `Change`

A construction or a reduction of a lane (design [§3.4](../language-design.md#34-processes-version-3)): when each of its hits comes, or goes. At any time the change that started last decides, and before any has the first.

```cpp
struct Change {
  enum class Type { Construction, Reduction };
  Type type = Type::Construction;
  Time start;
  std::vector<Time> at;  // for each of the lane's onsets
  // The same in the lane's pulses: the first pulse at or after each time.
  std::int64_t startPulse = 0;
  std::vector<std::int64_t> atPulse;
};
```

### `Shift`

A moment at which the offset of a lane changes (design [§3.4](../language-design.md#34-processes-version-3)). From then on, its pulse p plays what its pulse p - offset would without the shift.

```cpp
struct Shift {
  Time at;
  std::int64_t offset = 0;
  std::int64_t atPulse = 0;  // the lane's first pulse at or after `at`
};
```

### `Moving`

How the chance of a law moves (design [§3.10](../language-design.md#310-laws-version-5)), from its `keep` at `from` to `to` at `until`, in a straight line.

```cpp
struct Moving {
  Chance to;         // reduced
  Time from, until;  // in whole notes, from where the lane's pulses count
  // The same in whole numbers: pulse p is (p * step - start) / length of the way.
  std::int64_t step = 1, start = 0, length = 1;
};
```

### `PerformedLaw`

A law of a lane (design [§3.10](../language-design.md#310-laws-version-5)). A draw that `key` and a hit's pulse decide says whether the hit sounds, or which voice, step, length or dynamic it takes; `hitAt` makes it.

```cpp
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
```

### `keyText`

A law's key as 16 hexadecimal digits, as a result gives it (design [§4.3](../language-design.md#43-performing-a-document)).

```cpp
std::string keyText(std::uint64_t key);
```

### `PerformedLane`

All that a lane plays: its hits over one period, and beside them what processes, laws and changes do to them. Ask `heard` or `hitAt` what sounds at a pulse, since they take all of it into account.

```cpp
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
```

### `ChangedLane`

A lane from one of its changes to the next, or to its end: the whole of it, as if it had been so from pulse 0. Its own `then` is empty.

```cpp
struct ChangedLane {
  Time at;                  // in whole notes from where the lane's pulses count
  std::int64_t atPulse = 0;  // the lane's first pulse at or after `at`
  PerformedLane lane;
};
```

### `Sounding`

What is heard at one pulse of a lane.

```cpp
struct Sounding {
  std::int32_t level = 0;  // as in Hits: 1 for the strongest accent, 0 for none
  std::int32_t voice = 0;  // as in Hits; 0, the first, when nothing chooses
  std::int64_t step = 0;   // as in Hits; 0, the lane's own sound, when nothing chooses
  // How long it lasts, in whole notes, unless the next hit of its lane that sounds, or the end of the piece, comes sooner.
  // Empty for a lane that lists no lengths.
  std::optional<Pulse> length = {};
  std::optional<Dynamic> dynamic = {};  // empty for a lane that lists none
};
```

### `hitAt`

What sounds at pulse `pulse`, 0 or later, of `lane`, and empty when nothing does (design [§3.4](../language-design.md#34-processes-version-3), [§3.8](../language-design.md#38-voices-version-4) to [§3.11](../language-design.md#311-lengths-and-dynamics-version-6)). `playing` is that of the entry being played: only a law that redraws asks it. `law` is the one that a grid gives the lane in that entry, if any: `lawOf` finds it. As `heard`, which gives its level alone, it allocates nothing and takes no lock.

```cpp
std::optional<Sounding> hitAt(const PerformedLane& lane, std::int64_t pulse, std::int64_t playing = 0,
                              const PerformedLaw* law = nullptr);
```

### `heard`

The accent level at which pulse `pulse`, 0 or later, of `lane` sounds, 0 for a hit that is not accented, and empty when it does not sound (design [§3.4](../language-design.md#34-processes-version-3), [§3.10](../language-design.md#310-laws-version-5)). Pulses count on past the lane's period. It allocates nothing and takes no lock, and its time grows only with the number of breaks and the logarithm of the numbers of hits, changes, shifts and weights: a law's draw is found at once, however far on.

```cpp
std::optional<std::int32_t> heard(const PerformedLane& lane, std::int64_t pulse, std::int64_t playing = 0,
                                  const PerformedLaw* law = nullptr);
```

### `sounds`

Whether pulse `pulse` of `lane` sounds, at any level: see `heard`.

```cpp
bool sounds(const PerformedLane& lane, std::int64_t pulse, std::int64_t playing = 0,
            const PerformedLaw* law = nullptr);
```

### `reduce`

The same lane over the shortest period after which its hits, their levels, voices, steps, lengths, dynamics and times of change, and which of them its laws concern, all repeat (design [§4.1](../language-design.md#41-capabilities)). What a law draws does not repeat, and is the same for the lane this gives. An engine that fills a fixed number of steps fills them from this. Allocates, in proportion to the period; not for an audio thread.

```cpp
PerformedLane reduce(const PerformedLane& lane);
```

### `PerformedPassage`

One passage of an arrangement: what it plays, over and over from pulse 0, wherever an entry plays it.

```cpp
struct PerformedPassage {
  std::string name;
  std::vector<PerformedLane> lanes;     // only those it plays, in the order of `ensemble.lanes`
  std::optional<EvaluatedMeter> meter;  // the one in force in it, if any
};
```

### `GivenLaw`

The law that a cell of a grid gives a lane in one entry (design [§3.10](../language-design.md#310-laws-version-5)).

```cpp
struct GivenLaw {
  std::string lane;
  PerformedLaw law;
};
```

### `PlacedPassage`

One section of an arrangement: an entry, or one playing of an entry that has `times` (design [§3.7](../language-design.md#37-arrangement-version-2)).

```cpp
struct PlacedPassage {
  std::string passage;
  Time start, length;  // in whole notes; it ends where the next one starts
  std::int64_t playing = 0;  // how many entries before it name the same passage (design §3.10)
  std::vector<GivenLaw> laws = {};  // those a grid gives, of lanes the passage plays, in the order of `ensemble.lanes`
};
```

### `lawOf`

The law that a grid gives the lane named `lane` in `entry`, or null. It points into `entry`. It allocates nothing.

```cpp
const PerformedLaw* lawOf(const PlacedPassage& entry, std::string_view lane);
```

### `Performance`

A document with statements gives `lanes`, and `meter` if it has one. One with an arrangement gives `passages` and `arrangement`, which is empty otherwise.

```cpp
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
```

### `Refusal`

One reason why a document is not performed, and where in its text that is.

```cpp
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
```

### `perform`

What the document in `json` plays, or every reason why it does not that the stage it failed at gives. With `capabilities`, what that engine cannot play is refused as well. `limits` bounds the work. It throws nothing. `seed`, from 0 to 9007199254740991, takes the place of the document's own. It does not stand in for one: a document with a law and no seed is malformed.

```cpp
std::variant<Performance, std::vector<Refusal>> perform(
    std::string_view json, const std::optional<Capabilities>& capabilities = {},
    Limits limits = {}, std::optional<std::int64_t> seed = {});
```

### `TimedHit`

One hit of a lane, with its time in the arrangement.

```cpp
struct TimedHit {
  Time at;             // in whole notes from the start of the arrangement
  std::int32_t level;  // as in Hits: 1 for the strongest accent, 0 for none
  std::int32_t voice = 0;  // as in Hits; 0, the first, when nothing chooses
  std::int64_t step = 0;   // as in Hits; 0, the lane's own sound, when nothing chooses
  std::optional<Pulse> length = {};     // as in Sounding: it is not cut where the next hit comes sooner
  std::optional<Dynamic> dynamic = {};  // as in Sounding
};
```

### `hitsOf`

Every hit of `lane` that sounds while `entry` plays, in order. `lane` is one of the lanes of the passage `entry` names, both as `perform` gave them. An arrangement can last far longer than its text suggests, so more pulses than `limits.maxWork`, silent ones included, is `TooMuchWork`, found before any memory is allocated; a time whose working 64 bits do not hold is `PeriodTooLong`. With a `maxWork` of `INT64_MAX` the caller must be able to hold them all. Allocates, in proportion to the hits; not for an audio thread.

```cpp
Result<std::vector<TimedHit>> hitsOf(const PlacedPassage& entry, const PerformedLane& lane,
                                     Limits limits = {});
```

## `capabilities.h`

An engine's capability declaration, and the check of a read document against it (design [§4.1](../language-design.md#41-capabilities)). Reading and checking allocate, and must not run on an audio thread. Defined in the groovespec\_json library.

`check` does its work in this order. First it evaluates the document as `perform` does, each name once, and returns the first evaluation error unchanged: a document that does not evaluate is not a capability problem. The evaluator's `Limits` are not the engine's `maxPeriod`, which applies only to played lanes. Then it lists everything missing: first `lanes`, when the document declares more lanes than `maxLanes`; then `arrangement`, or if the engine performs one, `passages` and `entries`, when the document has more than it holds; then, passage by passage where there is an arrangement, the statements in order: for a process, `process` when `processes` lacks its type; for a `voice`, each operator of its `where`, and then `voices` when its lane names more than `maxVoices`; for a `pitch`, its operators likewise, and then `pitch`, or `pitch-unit` and `pitch-range`, unless its lane has an origin; for a `play`, each operator the statement uses that `operators` lacks, once, in the order first met reading depth-first and left to right through the pattern, then the accent, and then what it changes to (a `ref` counts as the operator `ref` and is then read as its target); then `accent`, `accent-levels`, `pulse`, and `period` and `changes`; and then, for a lane that has an origin, `pitch-origin`, or `pitch-unit` and `pitch-range`, and for one that lists them `lengths` and `dynamics`. The period is the shortest after which the lane repeats, hits, accents, voices, steps and what a law concerns together, as `reduce(const PerformedLane&)` finds it, and of a lane that changes the longest of its stretches'.

### `Tunable`

What an engine can tune (design [§3.9](../language-design.md#39-tuning-version-4)): by which units, and from which step to which.

```cpp
struct Tunable {
  std::vector<Pulse> units;  // each a fraction of an octave
  std::int64_t low = 0, high = 0;  // the least and the greatest there are, for no limit
  bool anyUnit = false;      // whether it needs no list of them
  // The lowest and the highest note it plays, in semitones from middle C. Empty: no lane that has an origin.
  std::optional<std::pair<std::int32_t, std::int32_t>> notes = {};
};
```

### `Capabilities`

What an engine can play, as its declaration says (design [§4.1](../language-design.md#41-capabilities)).

```cpp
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
```

### `Missing`

One thing that a document needs and an engine lacks.

```cpp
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
bool operator==(const Missing& a, const Missing& b);
bool operator!=(const Missing& a, const Missing& b);
```

### `describe`

What is missing in one sentence for a person, naming the lane and the numbers: "lane 'b2' needs a period of 77 pulses; this engine's limit is 64".

```cpp
std::string describe(const Missing& missing);
```

### `check`

Everything that `document` needs and an engine with `capabilities` lacks, in the order given at the top. Empty when the engine can play it.

```cpp
Result<std::vector<Missing>> check(const Document& document, const Capabilities& capabilities,
                                   Limits limits = {});
```

### `readCapabilities`

Reads a declaration from JSON. What is wrong with one is an `InvalidArgument`, with the JSON Pointer of the fault in its message.

```cpp
Result<Capabilities> readCapabilities(std::string_view json);
```

## `document.h`

Reading a document: the types a reader returns and the problems it reports. Reading checks shape only and does not evaluate. Whether an operator's arguments are legal, and whether a `ref` names a pattern that exists, is decided by `evaluate`, so there is one place that decides what an operator accepts. Reading allocates; it must not run on an audio thread.

Reading stops at the first malformed fault, so a refused document holds that one problem. The first fault is the first in this order: the text as JSON; the root is an object; `schemaVersion`; the root's keys; the presence of `ensemble`, and of `statements` or of `passages` and `arrangement`; then `title`, `comment`, `seed`, `ensemble`, `patterns`, `meter`, and `statements` or `passages` and `arrangement`, whatever order they are written in. Within every other object: its keys in the order written, each allowed there; then the keys it requires; then its values in the order written. An expression is read as the language design's [§4.2](../language-design.md#42-reading-a-document) orders it.

### `toString`

A pulse as a document writes it: "1/16".

```cpp
std::string toString(const Pulse&);
```

### `Position`

Where a value starts in the text, counting from 1; 0 when unknown, as in a Document built in code.

```cpp
struct Position {
  std::size_t line = 0, column = 0;
};
```

### `Tuning`

How a lane is tuned (design [§3.9](../language-design.md#39-tuning-version-4)): the steps from `low` to `high`, each `unit` of an octave from the next, round step 0, which is the drum's own sound or, where there is one, the note `origin`.

```cpp
struct Tuning {
  Pulse unit;  // a fraction of an octave, reduced
  std::int64_t low = 0, high = 0;
  std::optional<std::int32_t> origin = {};  // in semitones from middle C, -48 to 71
};
```

### `noteName`

The name of a note that `Tuning::origin` can hold, as a result gives it: "C#3", never "Db3".

```cpp
std::string noteName(std::int32_t semitones);
```

### `Dynamic`

The marks of loudness (design [§3.11](../language-design.md#311-lengths-and-dynamics-version-6)), the softest first.

```cpp
enum class Dynamic { ppp, pp, p, mp, mf, f, ff, fff };
```

### `toString`

A mark as a document writes it: "mf".

```cpp
std::string toString(Dynamic dynamic);
```

### `Lane`

One lane of the ensemble, as it is declared.

```cpp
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
```

### `Accent`

One item of a play's `accent`: a pattern, or the name of a level of the meter.

```cpp
struct Accent {
  std::optional<Pattern> pattern;  // empty when the item names a level
  std::string level = {};          // the level's name; empty when it is a pattern
  Position at = {};
};
```

### `Then`

What a statement changes to as it plays (design [§3.5](../language-design.md#35-the-play-statement), [§3.9](../language-design.md#39-tuning-version-4)): from the start of bar `bar`, its pattern or its scale is this one, as if it had been so from the start.

```cpp
struct Then {
  std::int64_t bar = 1;  // from 1, and above that of the one before
  Pattern pattern;
  Position at = {};  // of the pattern
  std::optional<std::int32_t> origin = {};  // of a scale: the note it is counted from; empty for that of its statement
};
```

### `Play`

One `play` statement. A lane is played when a `play` names it.

```cpp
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
```

### `Process`

One `process` statement (design [§3.4](../language-design.md#34-processes-version-3)). Its bars count from the start of what holds the statement and are those of the meter in force there.

```cpp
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
```

### `Choice`

One `voice`, `pitch`, `length` or `dynamic` statement (design [§3.8](../language-design.md#38-voices-version-4), [§3.9](../language-design.md#39-tuning-version-4), [§3.11](../language-design.md#311-lengths-and-dynamics-version-6)): what each hit of its lane takes. A step is itself, and any other is its place in the lane's list, from 0.

```cpp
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
```

### `Chance`

How likely something is: `num` times in `den`, reduced, from 0/1 to 1/1.

```cpp
struct Chance {
  std::int64_t num = 1, den = 1;  // den at most 2147483647
};
```

### `Weight`

How often a law draws a voice, a step, a length or a dynamic: `weight` times in the sum of its law's weights.

```cpp
struct Weight {
  std::int64_t of = 0;  // as a Choice gives it: a step, or a place in the lane's list
  std::int64_t weight = 0;
};
```

### `WeightPlace`

A weight of every step that a pattern of steps contains (design [§3.10](../language-design.md#310-laws-version-5)).

```cpp
struct WeightPlace {
  std::int64_t weight = 0;
  Pattern in;
  Position at = {};
  std::optional<std::int32_t> origin = {};  // the note it is counted from; empty for that of its law
};
```

### `Span`

Bars `from` to `to` after the start, with `from` at least 0 and below `to`.

```cpp
struct Span {
  std::int64_t from = 0, to = 1;
};
```

### `Law`

One `law` statement (design [§3.10](../language-design.md#310-laws-version-5)): what is drawn for its lane.

```cpp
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
```

### `Grid`

Chances by lane and by section of the arrangement (design [§3.10](../language-design.md#310-laws-version-5)), each a law with `Keep`. A section is one playing of an entry.

```cpp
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
```

### `MeterLevel`

One level of a meter: its name, and the pulses that it holds.

```cpp
struct MeterLevel {
  std::string name;
  Pattern pattern;  // counted in the meter's pulse
  Position at = {};
};
```

### `Meter`

A meter as its levels, strongest first. A short form reads as the levels it stands for (design [§3.6](../language-design.md#36-meter-version-2)).

```cpp
struct Meter {
  Pulse pulse;
  std::vector<MeterLevel> levels;  // names all different, "bar" among them
  bool shortForm = false;          // written "4/4" or as groups, so no level has a place
  Position at = {};
};
```

### `Passage`

A named part of an arrangement (design [§3.7](../language-design.md#37-arrangement-version-2)).

```cpp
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
```

### `Entry`

One entry of an arrangement: a passage, for `count` bars, or for `count` pulses of the lane `of`, or for `length` in whole notes; and as many times over as `times` says, each a section of its own (design [§3.7](../language-design.md#37-arrangement-version-2)).

```cpp
struct Entry {
  std::string passage;
  std::int64_t count = 1;
  std::string of = {};  // empty when the count is of bars
  Position at = {};
  std::optional<Pulse> length = {};  // where there is one, `count` and `of` say nothing
  std::int64_t times = 1;
};
```

### `Document`

A spec as it was written, with its parts in the order of the text. It has `plays`, or it has `passages` and an `arrangement` that is not empty.

```cpp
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
```

### `Problem`

One reason why a text cannot be read as a document, and where it is.

```cpp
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
```

### `read`

A document, or the reasons it cannot be read: one Malformed problem, or the reserved constructs it holds. Reading checks shape only; it does not evaluate. Defined in the groovespec\_json library.

```cpp
std::variant<Document, std::vector<Problem>> read(std::string_view json);
```

## `pattern.h`

The pattern value: a rhythm written as a formula.

The formula is the pattern (design principle 9). A Pattern records how a rhythm was written, such as euclid(5, 16) or the complement of a named pattern, and never the onsets computed from it. Two patterns that produce the same onsets but are written differently are different formulas.

Evaluating a pattern allocates and may take time proportional to its period. Evaluation must not run on an audio thread: evaluate on a control thread and hand the audio thread the result.

Factories do not validate. Whether a pattern is legal is decided in one place, when it is evaluated.

### `Pattern`

A rhythm as it was written: an operator, its numbers, and the patterns it works on. The static functions make one, and the rest take it apart. A moved-from Pattern may only be assigned to or destroyed.

Its functions are `euclid`, `residue`, `cells`, `fixed`, `unite`, `intersect`, `complement`, `rotate`, `ref`, `moduli`, `op`, `ints`, `list`, `operands`, `name`.

```cpp
class Pattern {
public:
    enum class Op { Euclid, Residue, Cells, Fixed, Union, Intersect, Complement, Rotate, Ref, Moduli };

    // What becomes of a remainder that a smaller modulus leaves no room for.
    enum class Room { Wrap, Drop };

    // euclid(k, n): ints() = {k, n}.
    static Pattern euclid(std::int64_t k, std::int64_t n);
    // residue(modulus, residues): ints() = {modulus}, list() = residues.
    static Pattern residue(std::int64_t modulus, std::vector<std::int64_t> residues);
    // cells(lengths): list() = the cell lengths, in order.
    static Pattern cells(std::vector<std::int64_t> lengths);
    // fixed(pulses, period): ints() = {period}, list() = pulses.
    static Pattern fixed(std::vector<std::int64_t> pulses, std::int64_t period);
    // union: operands() = the patterns united, in the order written.
    static Pattern unite(std::vector<Pattern> operands);
    // intersect: operands() = the patterns intersected, in the order written.
    static Pattern intersect(std::vector<Pattern> operands);
    // complement: operands() = {the pattern complemented}.
    static Pattern complement(Pattern operand);
    // rotate(p, by): operands() = {p}, ints() = {by}.
    static Pattern rotate(Pattern operand, std::int64_t by);
    // ref(name): name() = the referenced pattern's name.
    static Pattern ref(std::string name);
    // moduli(p, changes, room): p with each modulus `first` of its `residue`s made `second`, all at once
    // (design §3.1). operands() = {p}, list() = the changes, first and second by turns, ints() = {0 to
    // wrap, 1 to drop}.
    static Pattern moduli(Pattern operand, const std::vector<std::pair<std::int64_t, std::int64_t>>& changes,
                          Room room = Room::Wrap);

    Op op() const;
    // Integer arguments; their meaning per operator is documented on the factories.
    // Empty for operators that take none.
    const std::vector<std::int64_t>& ints() const;
    // List argument: residues, cell lengths, fixed pulses or changes of moduli. Empty otherwise.
    const std::vector<std::int64_t>& list() const;
    // Sub-patterns of union, intersect, complement, rotate and moduli. Empty otherwise.
    const std::vector<Pattern>& operands() const;
    // The referenced name for Ref. Empty otherwise.
    const std::string& name() const;
};
```

### `operator==`

Structural equality: the same operator written with the same arguments. It compares formulas, not rhythms; equality in the language (design [§3.1](../language-design.md#31-pattern-stratum--a-term-algebra)) is sameRhythm on the evaluated onsets, so euclid(2, 4) and residue(2, {0}) differ here and are the same rhythm there.

```cpp
bool operator==(const Pattern& a, const Pattern& b);
bool operator!=(const Pattern& a, const Pattern& b);
```

### `PatternTable`

The patterns that a document names, by name.

```cpp
using PatternTable = std::map<std::string, Pattern>;
```

## `evaluate.h`

Evaluation: a Pattern, and the names it refers to, become Onsets.

Evaluation allocates, in proportion to the period, and must not run on an audio thread. Evaluate when a document is loaded and play from the result.

Names are resolved without recursion, and each is checked and built once however often it is referred to: once per call of the free functions, and once in the life of an Evaluator, which is what to use for more than one pattern of a document. Recursion depth is proportional to the nesting of one expression, not to the length of a chain of names.

Memory, beyond the result, grows in proportion to: one bit per pulse of each name reached, so to (names reached) x maxPeriod at most; and, while an expression is built, the onsets of the pattern being accumulated and of one operand at a time, along the nesting of that expression.

evaluateLane adds, beyond the above, memory in proportion to: the onsets of the hits and of the accent (each as evaluate holds them), the accent's period, and the result, whose period is at most maxPeriod.

evaluate checks only the patterns reached from the one it is given: an invalid named pattern that nothing refers to is not reported.

Errors are returned, never thrown. Whether a pattern is legal is decided here and nowhere else; the factories do not validate.

### `Limits`

What this evaluator will accept. It belongs to the evaluator and is not a rule of the language; an engine with a smaller limit declares its own.

```cpp
struct Limits {
    // The largest period of any step of an evaluation, intermediate or final. It
    // must be positive and small enough that a period of that many pulses can be
    // allocated; the guarantee that evaluation throws nothing holds within that.
    std::int64_t maxPeriod = 65536;
    // The most work one Evaluator does, so that a small document cannot ask for
    // minutes of it. Work is counted in pulses: each expression counts its period,
    // each part of a union or an intersection counts the period so far once more, and
    // each lane counts its period. A meter's level counts its own once more for each accent
    // that names it, and a passage's name counts its length for each play. `within` counts its range once for each part. An expression under changes of moduli counts 64 more, and what it reads once for each of them. The default allows 4,096 expressions of 4,096 pulses.
    // Counted before memory is allocated for onsets, so it bounds memory too.
    // INT64_MAX means no limit.
    std::int64_t maxWork = std::int64_t{1} << 24;
};
```

### `Error`

Why something cannot be evaluated.

```cpp
struct Error {
    enum class Kind {
        InvalidArgument,
        UnknownName,
        CircularName,
        PeriodTooLong,
        TooMuchWork,
        PassageLength,  // from a document's arrangement, never from a pattern
    };
    Kind kind = Kind::InvalidArgument;
    std::string message;
    // UnknownName, CircularName: the name concerned. PassageLength: the passage. Empty
    // otherwise.
    std::string name;
    // PeriodTooLong: the period of the first step that exceeded the limit (not
    // necessarily the period of the whole expression), and the limit it exceeded.
    // `needs` is 0 when that period does not fit in 64 bits, on every path.
    // TooMuchWork: `limit` is Limits::maxWork, and `needs` is 0, since evaluation
    // stops before it knows how much was needed.
    std::int64_t needs = 0;
    std::int64_t limit = 0;
    // PassageLength: the lane whose pulses the passage's length does not fit.
    std::string lane = {};
};
```

### `Result`

What a function gives when it can fail: the value, or an `Error`.

```cpp
template <class T>
using Result = std::variant<T, Error>;
```

### `evaluate`

The onsets of `pattern` over its period, with the period as written (use sameRhythm to compare rhythms written over different periods). The period is checked against `limits` before any memory is allocated for onsets.

```cpp
Result<Onsets> evaluate(const Pattern& pattern, const PatternTable& table = {}, Limits limits = {});
```

### `Hits`

A lane's onsets, and how strongly each is accented.

```cpp
struct Hits {
    // The hits unrolled over the lane's period.
    Onsets onsets;
    // levels[i] is the accent level of onsets.pulses[i]: 1 for the strongest, higher
    // for weaker, and 0 for a hit that is not accented. Same length as pulses.
    std::vector<std::int32_t> levels;
    // voices[i] is the voice of onsets.pulses[i], its place in the lane's list from 0 (design
    // §3.8). Empty when no statement chooses one, and every hit then has the first.
    std::vector<std::int32_t> voices = {};
    // steps[i] is how many steps onsets.pulses[i] is from the lane's own sound (design §3.9).
    // Empty when no statement chooses one, and every hit is then at 0.
    std::vector<std::int64_t> steps = {};
    // lengths[i] and dynamics[i] are what onsets.pulses[i] takes of the lane's lists, from 0 (design §3.11).
    // Empty for a lane that lists none, and where a law draws them.
    std::vector<std::int32_t> lengths = {};
    std::vector<std::int32_t> dynamics = {};
};
```

### `evaluateLane`

The lane of `hits` with an optional `accent`. A hit is accented when its pulse is also in the accent; an accent never adds a hit, so one on a rest has no effect. The lane's period is the lcm of the two periods as written (the hits' alone without an accent), refused against `limits` as in evaluate, and the hits are unrolled over it. An invalid pattern is returned as that pattern's own Error; the hits are checked before the accent, so when both are invalid the hits' Error is returned. Allocates, in proportion to the period; not for an audio thread.

```cpp
Result<Hits> evaluateLane(const Pattern& hits, const std::optional<Pattern>& accent,
                          const PatternTable& table = {}, Limits limits = {});
```

### `reduce`

The same lane over the shortest period after which it repeats, hits, accents, voices and steps together (design [§4.1](../language-design.md#41-capabilities)). A lane with no hits reduces to period 1. An engine that fills a fixed number of steps fills them from this, since a lane's own period is the period as written and may be longer than its rhythm. Allocates, in proportion to the period; not for an audio thread.

```cpp
Hits reduce(const Hits& hits);
```

### `EvaluatedMeter`

A meter, evaluated (design [§3.6](../language-design.md#36-meter-version-2)).

```cpp
struct EvaluatedMeter {
    Pulse pulse;
    std::int64_t bar = 1;               // the bar's length, in the meter's pulses
    std::vector<std::int64_t> weights;  // of each pulse in the meter's period
};
```

### `weightAt`

The metric weight of pulse `p`, 0 or later, of a lane whose pulse is `lane`: the number of levels it falls in, and 0 when it falls between the meter's pulses.

```cpp
std::int64_t weightAt(const EvaluatedMeter& meter, Pulse lane, std::int64_t p);
```

### `Evaluator`

Evaluates many patterns against one table, keeping each name's value, so that a chain of names costs its length once and not once for each pattern that reaches it. `Limits::maxWork` is for the whole life of an Evaluator. The table must outlive it. After an Error an Evaluator may still be used, and has forgotten only what it was in the middle of; work already counted stays counted.

Its functions are `evaluate`, `within`, `lane`, `over`, `weights`, `inLanePulses`, `countWork`, `evaluateName`, `evaluatedNames`.

```cpp
class Evaluator {
public:
    explicit Evaluator(const PatternTable& table, Limits limits = {});
    ~Evaluator();
    Evaluator(const Evaluator&) = delete;
    Evaluator& operator=(const Evaluator&) = delete;

    // As the free function `evaluate`.
    Result<Onsets> evaluate(const Pattern& pattern);

    // The numbers from `low` to `high`, both included, that `pattern` contains, in order, those
    // below 0 as well, since a pattern repeats both ways (design §3.9). It refuses what `evaluate`
    // does and for the same reason, but works no period out, so none is too long, but for that of a
    // `euclid`. More than 2147483647 numbers are too much work to look through. With `beyond`, a number is there
    // when the pattern contains the one that is that much above it, though no 64 bits hold that.
    Result<std::vector<std::int64_t>> within(const Pattern& pattern, std::int64_t low, std::int64_t high, std::int64_t beyond = 0);

    // The lane of evaluated `hits` and `accents`, strongest first. A hit's level is the
    // position, from 1, of the first accent that holds its pulse. The lane's period is
    // the lcm of them all, taken and refused against the limits in that order.
    Result<Hits> lane(const Onsets& hits, const std::vector<Onsets>& accents);

    // The same `lane` over the lcm of its period and all of `periods`, taken and refused
    // against the limits in that order.
    Result<Hits> over(const Hits& lane, const std::vector<std::int64_t>& periods);

    // The weight of each pulse in the lcm of the periods of a meter's evaluated `levels`.
    Result<std::vector<std::int64_t>> weights(const std::vector<Onsets>& levels);

    // The pulses of a lane whose pulse is `lane` that fall in `level`, an evaluated
    // level of a meter whose pulse is `meter`. The period is the least number of the
    // lane's pulses that lasts a whole number of the level's periods.
    Result<Onsets> inLanePulses(const Onsets& level, Pulse meter, Pulse lane);

    // Counts work the caller does for the same document, in pulses, against maxWork.
    std::optional<Error> countWork(std::int64_t pulses);

    // Evaluates the pattern the table names `name`, which must be in the table,
    // unless it has been already, or `within` has found it right. As §3.1 says, the name itself is met only when a
    // ref to it is read. Empty when it evaluates.
    std::optional<Error> evaluateName(const std::string& name);

    // The names evaluated so far, or met by `within`, each after every name it refers to.
    const std::vector<std::string>& evaluatedNames() const;
};
```

## `onsets.h`

The onsets of a pattern: which pulses of one period are hit.

This is what a pattern evaluates to. It is computed from a Pattern and never replaces it (design principle 9); the formula stays the value of record.

Reducing and comparing allocate, in proportion to the period. They must not run on an audio thread.

### `Onsets`

Which pulses of one period are hit.

```cpp
struct Onsets {
    // At least 1.
    std::int64_t period;
    // Sorted ascending, each in [0, period), without repeats.
    std::vector<std::int64_t> pulses;
};
```

### `operator==`

Exact equality: the same period and the same pulses. Two onset sets that describe the same rhythm over different periods are not equal here; use sameRhythm for that.

```cpp
bool operator==(const Onsets& a, const Onsets& b);
bool operator!=(const Onsets& a, const Onsets& b);
```

### `reduce`

The same rhythm over its shortest repeating period. All silent onsets reduce to period 1 with no pulses; all pulses hit reduce to period 1 with pulse 0.

```cpp
Onsets reduce(const Onsets& onsets);
```

### `sameRhythm`

True when both reduce to the same period and pulses. Cost is proportional to the two periods, not to their product.

```cpp
bool sameRhythm(const Onsets& a, const Onsets& b);
```

## `pulse.h`

Lengths and times, exactly: the pulse a lane and a meter each have, and when a passage or a hit falls.

### `Pulse`

A fraction of a whole note, each part at least 1, reduced: "2/32" reads as 1/16.

```cpp
struct Pulse {
  std::int64_t num, den;
};
bool operator==(const Pulse& a, const Pulse& b);
bool operator!=(const Pulse& a, const Pulse& b);
```

### `Time`

A time or a length in whole notes, reduced, 0 or later: 0 is 0/1.

```cpp
struct Time {
  std::int64_t num = 0, den = 1;
};
bool operator==(const Time& a, const Time& b);
bool operator!=(const Time& a, const Time& b);
```
