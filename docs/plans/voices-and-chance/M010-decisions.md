---
class: gated
---

# M010 — decisions

Append-only. Every question asked while planning and executing M010, its answer,
and every choice made on the owner's behalf.

## 2026-12-27 — planning M010

- **Decision:** one design covers the three slices — **Why:** a pitch, a length and a dynamic are declared and chosen in one way.
- **Q:** Is the design approved: an origin is a note's name, `from` makes a sieve the scale, numbers then count its members with 0 the first at or above the origin, lengths and dynamics are lists like `voices`, and a number the sieve
  lacks is refused? — **A:** Approve.
- **Q:** Should a law be able to draw as if it stood in another passage, by an optional `like`? It goes beyond the ledger. The vision expected one seed to keep a line's shape from one sieve to the next, and version 5 does that only within one passage.
  — **A:** Add `like`, as recommended. `VC39` and a line of S01's definition of done hold it.
- **Q:** What happens when a note is longer than the gap to the next in its lane? — **A:** The next note cuts it, as recommended.
- **Q:** Should the JavaScript module's hits say their voice, step, length and dynamic? — **A:** Yes, in M010, as recommended. `VC40` and a line of S03's definition of done hold it.
- **Decision:** nothing in M010 says what Xenakis did — **Why:** the ledger allows a claim checked against a published source or none, and the language does not need one.
- **Deferred:** whether the demo sounds right waits at `M010/S03` task 3 — **Why:** only the owner can say.

## 2026-12-27 — executing M010/S01

Judgment calls, each made where the approved design left a detail open.

- **Decision:** the octave of an origin is its letter's, so `Cb4` is `B3` and `B#3` is `C4`; `Cb0` and `B#9` are not origins — **Why:** that is how notes are written, and the notes those two would be have no name to give in a result.
- **Decision:** a result spells an origin with a sharp, never with a flat, `E#` or `B#` — **Why:** two spellings of one note must give one result.
- **Decision:** `"any"` for a `voice` is refused at the value of `voice`, not at the statement as the design's table has it — **Why:** the existing rule already refuses it there, and a refused version 5 document must be refused alike when raised to 6.
- **Decision:** `from` beside `keep` or `voice` in a law is refused at the value of `law`, as `in` without `keep` is; `from` in a `voice` statement is a key that is not allowed — **Why:** each follows the rule that stands beside it.
- **Decision:** a statement evaluates its `from` first, then the numbers that count in it, then each `in`, then a law's `loop` — **Why:** a number cannot be judged before its scale is known, and one order is needed so that every engine reports the same fault.
- **Decision:** a law's key beside a `from` is an integer within 64 bits, in its shortest form — **Why:** the same form as a step's key, whose bound was the lane's range.
- **Decision:** the refusals of a lane with an origin come after `period`, at its `play`, and its `pitch` statement or law tells only of operators and of its kind — **Why:** each hit of such a lane is a note though nothing chooses, so the play is what needs the engine's notes; telling twice would say nothing more.
- **Decision:** an evaluator may limit how wide a range it looks through for members, below 2^31 steps — **Why:** a range may be as wide as 64 bits, and a scale over one could not be held.
- **Decision:** `contains` of the plan is `Evaluator::within`, which gives the members from a low step to a high one — **Why:** every use needs the members of a range.
- **Decision:** the furthest step of a `pitch-range` refusal that 64 bits do not hold is given as the nearest that they do. — **Why:** the second evaluator showed that the exact number can need more, and every other number of a refusal fits 64 bits.
- **Decision:** §4.3 now says that a lane with an `origin` gives the step of what sounds, chosen or not, and §3.9 that the limit on the range looked through holds for `"any"` alone too. — **Why:** the cases had it so already, and the text did not say it.

## 2026-12-27 — executing M010/S02

- **Decision:** lengths and dynamics have a section of their own, §3.11, after the laws. — **Why:** the plan put it after §3.9, which would have renumbered §3.10, and the code, the cases and the pages cite that.
- **Decision:** a result gives the `length` and the `dynamic` of each hit, and no list of what the lane declares. — **Why:** the lists are in the document, and the hits say all that is played.
- **Decision:** an accent and a dynamic are both given, and the language says only that of two hits with the same mark the accented one is louder, and that the stronger of two levels is no softer. — **Why:** more would put one engine's loudness into the language.
- **Decision:** a length in a result is as the lane lists it, and is not cut where the next hit comes sooner. — **Why:** what sounds next can lie in another entry, and only an engine that plays in order knows it.
- **Decision:** `needs` and `check` ask for `lengths` and `dynamics` at the `play`, whether or not anything chooses. — **Why:** every hit of such a lane has one.

## 2026-12-27 — executing M010/S03

- **Decision:** a lane of notes that chooses among voices has a channel for each voice, as a tuned drum has, and still sounds as one line. — **Why:** a voice is another sound, and MIDI gives a channel one.
- **Decision:** the example engine holds a note for one pulse of its lane where the lane gives no lengths. — **Why:** the language leaves it to the engine, and a drum's short hold would make a melody of clicks.
- **Decision:** `--note` and `--tuned` are refused for a lane of notes. — **Why:** the spec says which notes they are, and an option that did nothing would mislead.
- **Decision:** the engine now takes a tuned drum in any unit too, with the pitch wheel. — **Why:** the same code writes both, and it had refused what it can now play.
- **Decision:** the engine picks a General MIDI sound from a melodic lane's name, a piano for any other. — **Why:** as it guesses drums, and a DAW replaces it.
- **Decision:** the refusals for a scale that is not an object, for a voice, a length or a mark that the lane does not list, and for a lane that lists none, now say what to do. — **Why:** a reader who had only the README made these mistakes on purpose, and the sentences did not help.
- **Q:** The owner hears the demo, `examples/pieces/two-fields.json`: does it sound right? — **A:** "the demo sounds right, close the slice"
