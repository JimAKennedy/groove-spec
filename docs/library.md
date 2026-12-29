---
class: gated
---

# Using the library in your engine

Status: current (2026-12-28)

This page takes you from an engine that knows nothing of groove specs to one that reads a spec, refuses what it cannot
play, and plays the rest. It starts with drums alone, one sound for each lane, which is all that most engines need.
[Voices and tuning](#add-voices-and-tuning) come after, and you can leave them out.

The code is from [`examples/midi-engine/`](../examples/midi-engine), which CI builds and
checks against a second evaluator on Linux, macOS and Windows. `drums.cpp` there is the
engine for drums alone, in one file, and `engine.cpp` the one that adds voices, tuning and chance.

[The language design](language-design.md) says what a spec means. The headers in `include/groovespec/` say what
each function promises.

## Add it to your build

<!-- from: examples/midi-engine/CMakeLists.txt region:fetch -->
```cmake
include(FetchContent)
FetchContent_Declare(groovespec
  GIT_REPOSITORY https://github.com/JimAKennedy/groove-spec.git
  GIT_TAG v7.0.0)
FetchContent_MakeAvailable(groovespec)
```

<!-- from: examples/midi-engine/CMakeLists.txt region:link -->
```cmake
target_link_libraries(engine PUBLIC groovespec::groovespec_json)
```

It needs C++17, brings in nothing else, and does not build its tests or its programs inside your project.
`groovespec::groovespec_json` reads specs. An engine that only builds patterns in code can link
`groovespec::groovespec`, which has no JSON in it.

## Say what you can play

An engine need not play the whole language. It declares what it can, and the library compares each spec with that, so
that your engine never plays a spec wrongly without saying so.

<!-- from: examples/midi-engine/drums.cpp region:declare -->
```cpp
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
```

Leave out `maxLanes`, `maxPeriod`, `maxPassages`, `maxEntries` or `pulses` where you have no limit. Anything else you leave out means that you lack it, or have one
of it: no processes, no arrangement, one accent level. The exception is `accent`: say `false` if you have none. This engine says nothing of voices, tuning, laws or lanes that change, so a spec that needs them is refused.
Section 4.1 of the language design defines every member.

## Read a spec, or refuse it

`perform` does it all: it reads the text, works out every lane, and checks it against your declaration. You get a
`Performance` or a list of `Refusal`s, never an exception.

<!-- from: examples/midi-engine/drums.cpp region:include -->
```cpp
#include <groovespec/capabilities.h>
#include <groovespec/perform.h>
```

<!-- from: examples/midi-engine/drums.cpp region:read -->
```cpp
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
```

- `reason` is a sentence to show a person. `kind`, `pointer` and the rest are for your program.
- Everything your engine lacks is listed at once. <!-- [verified: Perform.MissingCapabilities] -->
- What is wrong with the spec comes before what your engine lacks. <!-- [verified: Perform.EvaluationBeforeCapabilities] -->
- A small text can ask for a great deal of work. `Limits`, the last argument of `perform`, bounds it, and has safe
  defaults for specs from strangers. <!-- [verified: Perform.HostileChainIsRefusedByDefault] -->

## Know what you have

A `Performance` is one of two things:

- **A groove that loops for ever.** `lanes` has every lane, and `arrangement` is empty.
- **A piece with a length.** `arrangement` lists its entries as `PlacedPassage`s, each with the name of a passage, a start,
  a length and how often the passage has played before. `passages` has the lanes each one plays. A lane's pulses count from 0 again at the start of every entry.

A `PerformedLane` has a `name`, to match with your sounds, a `pulse`, which is the length of one step as a fraction of a whole note, and its hits over one
period. A lane may also have breaks, changes, shifts and laws, so do not play `hits` directly: ask one of the functions
below, which take them into account. This goes through either, with a `play` of your own:

<!-- from: examples/midi-engine/drums.cpp region:piece -->
```cpp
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
```

A `Time` is a fraction of a whole note. Keep it a fraction for as long as you can, and turn it into samples or ticks
last, so that lanes do not drift apart:

<!-- from: examples/midi-engine/drums.cpp region:samples -->
```cpp
// At 48000 samples a second and 120 quarter notes a minute.
constexpr std::int64_t kSamplesPerWhole = 96000;

std::int64_t sampleOf(groovespec::Time time) { return time.num * kSamplesPerWhole / time.den; }
```

## Play ahead

`hitsOf` lists every hit of a lane in one entry, in order, each with its time from the start of the piece and its accent
level. Use it to fill a sequence, draw a grid or write a file.

<!-- from: examples/midi-engine/drums.cpp region:ahead -->
```cpp
groovespec::Result<std::vector<Hit>> playAhead(const groovespec::PerformedLane& lane,
                                               const groovespec::PlacedPassage& entry) {
  const auto hits = groovespec::hitsOf(entry, lane);
  if (const auto* error = std::get_if<groovespec::Error>(&hits)) return *error;
  std::vector<Hit> out;
  for (const groovespec::TimedHit& hit : std::get<std::vector<groovespec::TimedHit>>(hits))
    out.push_back({sampleOf(hit.at), hit.level});
  return out;
}
```

It allocates memory, so do not call it from an audio thread. It gives an `Error` for more hits than `Limits` allows,
and for an entry whose length is not a whole number of the lane's pulses, which only one you made yourself can be.

## Play live

`heard` answers one question: does this pulse of this lane sound, and at which accent level? It allocates nothing and takes
no lock, so an audio callback can ask it.

<!-- from: examples/midi-engine/drums.cpp region:live -->
```cpp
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
```

The level is 1 for the strongest accent, 2 and up for weaker ones, and 0 for a hit with none, so it is not a loudness: the example engine
plays 1, 2, 3 and 0 at MIDI velocities 120, 104, 88 and 72. A pulse that is silent gives nothing. A groove that loops has no `end`. `sounds` is the
same question without the level.

Both ways give the same hits. The examples' tests play specs both ways to prove it. That of the
engine in `engine.cpp` also counts the memory allocated while playing live, which must be none.

**If your engine fills a fixed number of steps,** use `reduce`, which gives a lane over the shortest period after which it
repeats. <!-- [verified: Process.ReduceKeepsWhatIsHeard] -->

## Add voices and tuning

A lane can have several sounds, such as a hat that is closed or open, and it can be tuned. Until your declaration says
otherwise, a spec that uses either is refused, with what it needs, and every other spec plays as before.
<!-- [verified: Voice.TheRefusalForAPerson] --> <!-- [verified: Pitch.TheRefusalsForAPerson] -->

To play them, say how many voices of one lane you hold, and which steps you can tune by and how far. Both need version 4 of the
declaration:

<!-- from: examples/midi-engine/engine.cpp region:declare -->
```cpp
std::string_view declaration() {
  return R"({"capabilitiesVersion": 7,
 "operators": ["euclid", "residue", "cells", "fixed", "union", "intersect",
               "complement", "rotate", "ref", "moduli"],
 "accent": true,
 "accentLevels": 3,
 "processes": ["break", "construction", "reduction", "phase-shift-lock"],
 "laws": ["keep", "voice", "pitch", "length", "dynamic"],
 "maxVoices": 16,
 "pitch": {"range": [-48, 48], "notes": ["C0", "G9"]},
 "lengths": true,
 "dynamics": true,
 "maxChanges": 64,
 "movingKeep": true,
 "grid": true,
 "maxLanes": 16,
 "maxPeriod": 4096,
 "arrangement": true,
 "maxPassages": 64,
 "maxEntries": 1024}
)";
}
```

Then ask `hitAt` where you asked `heard`. It gives a `Sounding`, with the `level`, the `voice` and the `step`, and it too allocates
nothing. The loop is otherwise the one above. This is the line in `engine.h`, which counts in MIDI ticks:

<!-- from: examples/midi-engine/engine.h region:hit -->
```cpp
if (const auto hit = groovespec::hitAt(*p.line->lane, p.pulse, p.line->playing, p.line->law))
  play(noteOf(tick, *p.line, *hit));
```

- **`voice`** counts in `PerformedLane::voices`, the names the lane gives its sounds, so `lane.voices[hit->voice]` is `"open"`. Match
  the names to your sounds before you start to play. The list is empty for a lane whose spec chooses among no voices, and
  `voice` is then 0: play the lane's ordinary sound.
- **`step`** is 0 for the lane's own sound. `PerformedLane::unit` is how far apart two steps are, as a fraction of an octave, so
  a hit's frequency is `own * std::exp2(double(hit->step) * lane.unit->num / lane.unit->den)`. It is empty for a lane that no
  statement tunes.
- **`origin`** of a `PerformedLane` is there when the lane plays notes: the note at step 0, in semitones from middle C, and `noteName` gives its name. The
  frequency is then `middleC * std::exp2(*lane.origin / 12.0 + double(hit->step) * lane.unit->num / lane.unit->den)`, with the frequency you give middle C.
  To take such lanes, add your lowest and highest note to `"pitch"`, as `"notes": ["C0", "G9"]`, with `capabilitiesVersion` 6. You may then
  leave out `units` and `range` if you have no such limits. <!-- [verified: Capabilities.ReadsAndDescribesTheNotesAnEnginePlays] -->
- **`length`** and **`dynamic`** are there where the lane says how long its notes last and how loud they are. `length` is a `Pulse`, a fraction of a whole note. Stop the
  note after it, or when the lane's next hit sounds, whichever is sooner, and at the end of the piece. `dynamic` is a `Dynamic`, one of the eight marks from `ppp`
  to `fff`, and `toString` writes it. An accent is a stress upon it: of two hits with the same mark, the one with an accent is louder. To take such lanes, add
  `"lengths": true` and `"dynamics": true` to your declaration, with `capabilitiesVersion` 6. <!-- [verified: Length.WhatAnEngineDeclares] -->
- A `TimedHit` from `hitsOf` has the same members. <!-- [verified: Length.HitsOfAnEntryAreAsHitAt] --> <!-- [verified: Voice.HitsOfAnEntryAreAsHitAt] -->
  <!-- [verified: Pitch.HitsOfAnEntryAreAsHitAt] -->

## Lanes that change

From version 7 a lane can change at some of its bars, to another rhythm or another scale. If you ask `hitAt`, `heard`, `sounds` or `hitsOf` for its hits you have nothing
more to do, since each finds what the lane is at the pulse you ask for. <!-- [verified: Then.GivesEachStretchAtItsPulse] --> <!-- [verified: Then.ListsHitsAcrossChangesWithinTheLimit] -->

Say how many times one lane may change, with `"maxChanges": 64` and `capabilitiesVersion` 7, and add `"moduli"` to your `operators`. Without `maxChanges` a spec whose lanes
change is refused. <!-- [verified: Then.ADeclarationSaysHowManyChanges] -->

If you do read a lane's `hits` yourself, `PerformedLane::then` has the changes, in order. Each is a `ChangedLane`: the time `at` which it comes, `atPulse`, the lane's first pulse from
then on, and `lane`, the whole of the lane as if it had been so from pulse 0. The number of voices, the unit and the lists of lengths and dynamics are the same throughout.
<!-- [verified: Laws.AChangedLaneIsWhatItWouldHaveBeenFromTheStart] -->

## Add chance

A spec can keep each hit of a lane by chance, with a `law`, or draw its voices or its steps by weight. The library makes the draw, exactly as
every other engine does, so there is little to do:

1. Add `"laws": ["keep", "voice", "pitch"]` to your declaration, or those of the three you want, with `capabilitiesVersion` 5. Until then a spec with a law is refused, by the name of the kind.
   <!-- [verified: Capabilities.ReadsAndDescribesTheKindsOfLaw] -->
2. Where the spec has an arrangement, give `hitAt`, `heard` or `sounds` the `playing` of the entry after the pulse. A law may draw anew each time its
   passage plays, and this says which time it is. Without it every entry sounds as the first. `hitsOf` takes it from the entry. <!-- [verified: Law.HitsOfAnEntryAreThoseOfItsPlaying] -->
3. Ask as before in every other way. A hit that is not kept is not there. The answer for one pulse needs nothing of those before it, and
   allocates nothing. <!-- [verified: Law.HitsOfAnEntryAreAsHitAt] -->
4. A voice or a step that is drawn is in the `voice` and `step` of what `hitAt` and `hitsOf` give, as one a statement chose is. Do not read them from
   `PerformedLane::hits`, which has none for such a lane. <!-- [verified: Law.HitsOfAnEntryHaveTheVoicesAndStepsOfHitAt] -->

A spec has a `seed`, so it plays the same every time. To play it with another, give the number as the last argument of `perform`; the example
engine has `--seed` for that. A spec that has a law and no seed is refused even so. <!-- [verified: CommandSeed.DoesNotStandInForTheDocuments] -->

If you make the draws yourself, `PerformedLane::laws` has what you need: a `PerformedLaw` has its `kind`, the chance to `keep` a hit and the onsets it concerns in `in`, or a list of `weights`,
after how many pulses its draws come round in `loop`, what it does `again`, and its `key`, which `keyText` writes as the JSON result does. §3.10 of the language design is the arithmetic.
Where the chance moves, the law has a `Moving`: the chance it moves `to`, the times `from` and `until`, between which it moves, and the same in whole numbers for finding it at a pulse without rounding.

A `grid` gives chances by lane and by section. Say that you perform it with `"grid": true` in your declaration, and that you perform a chance that moves with `"movingKeep": true`, both with
`capabilitiesVersion` 7. Until then a spec that needs them is refused. `PlacedPassage::laws` holds a `GivenLaw` for each lane it concerns in that entry. `hitsOf` takes them from the entry itself. To ask about single pulses, find the
lane's law with `lawOf` once, when the entry starts, and give the pointer to `hitAt`, `heard` or `sounds` after the `playing`; it is null where the grid says nothing of the lane.

## Check your engine

[`conformance/`](../conformance/README.md) holds specs with the result any correct engine must give. If your engine uses
this library, they show that you use it rightly. If it does not, they are how you know it agrees.

## Everything there is

| Header | What it has |
|---|---|
| `perform.h` | `perform`, `heard`, `hitAt`, `sounds`, `hitsOf` and `reduce`. Their types: `Sounding`, `Performance`, `PerformedLane`, `PerformedPassage`, `PlacedPassage`, `TimedHit`, `Refusal`, `Break`, `Change` and `Shift` for what processes do to a lane, `ChangedLane` for what a lane becomes at a bar of its `then`, and `PerformedLaw` for what is drawn, whose key `keyText` writes, with a `Moving` where its chance moves. `lawOf` finds the `GivenLaw` that a grid gives a lane in an entry |
| `capabilities.h` | `readCapabilities` reads a declaration into `Capabilities`, whose `pitch` is a `Tunable`. `check` compares a document with it and gives a `Missing` for each thing lacking, and `describe` puts one in a sentence. `perform` calls them for you |
| `document.h` | `read` gives the spec as it was written, a `Document`, or a list of `Problem`s. Use it to show or edit a spec. It holds `Lane`, `Play`, `Then`, `Accent`, `Process`, `Tuning`, `Choice`, `Law` with its `Chance`, and the `Span` it moves over, or its `Weight`s, `Grid`, `Meter`, `MeterLevel`, `Passage` and `Entry`, each with its `Position` in the text. `toString` writes a pulse as `"1/16"` |
| `pattern.h` | `Pattern`, to build patterns in code: `euclid`, `residue`, `cells`, `fixed`, `unite`, `intersect`, `complement`, `rotate`, `ref` and `moduli`. `op`, `ints`, `list`, `operands` and `name` take one apart. A `PatternTable` holds the named ones |
| `evaluate.h` | `evaluate` gives the `Onsets` of a pattern and `evaluateLane` the `Hits` of a lane, each as a `Result`: the value or an `Error`. `weightAt` gives the metric weight of a pulse under an `EvaluatedMeter`. `Limits` bounds the work. `Evaluator` does the same for many patterns, evaluating each name once: `within`, the numbers of a range that a pattern contains, for a scale, `evaluate`, `lane`, `over`, `weights`, `inLanePulses`, `countWork`, `evaluateName` and `evaluatedNames` |
| `onsets.h` | `Onsets`, a period and the pulses in it. `reduce` gives its shortest period, and `sameRhythm` compares two however they were written |
| `pulse.h` | `Pulse` and `Time`, both fractions of a whole note |

## From Python

`python/groovespec/` is a second evaluator, written without sight of the first so that the two can check each other. It needs
Python 3.10 and nothing installed. `perform` takes the bytes of a spec, and of a declaration if you have one, and returns a
dictionary. `heard`, `hit_at` and `sounds` take a lane of it, a pulse, the `playing` of the entry, and the law that the entry's `laws` has for the lane. It is made to be checked against and not to be fast, and its
refusals have no sentence. The command `groovespec json` gives the same result, with a sentence for each refusal.
