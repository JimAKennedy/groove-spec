---
class: gated
---

# Using the library in your engine

Status: current (2026-12-28)

[Chapter 12 of the guide](guide/12-your-own-engine.md) takes an engine that knows nothing of groove specs to one that reads a spec, refuses what it cannot play, and
plays drums, one sound for each lane. Most engines need no more. **Start there.** It has how to add the library to your build, declare what you can play, read a spec, and play
it ahead or live.

This page goes on from it. It adds what lies beyond drums, each part on its own, so take those you want and leave the rest:
[voices and tuning](#add-voices-and-tuning), [lanes that change](#lanes-that-change) and [chance](#add-chance). At the end is [everything there is](#everything-there-is).

The code is from `engine.cpp` in [`examples/midi-engine/`](../examples/midi-engine), which CI builds and checks against a second evaluator on Linux, macOS and Windows. It is the engine of
the chapter, `drums.cpp`, with all of these added and a MIDI file at the end. [The language design](language-design.md) says what a spec means, and the headers in `include/groovespec/` what
each function promises.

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
