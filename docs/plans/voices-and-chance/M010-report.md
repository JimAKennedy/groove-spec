---
class: gated
---

# M010 — report: A sieve can be a scale

Written at the review gate of `/jk:auto`, from the ledger, git and the decisions file, on branch
`milestone/M010-pitch` at `d4da990`. The next step is a person reading it and choosing whether
to run `/jk:ship`.

## M010 — A sieve can be a scale

A person can write a scale as a sieve, let a law or a cycle choose from it, and hear the
harmony turn when the next passage has other moduli.

**Demo:** A lane of notes a quarter tone apart, drawn from a sieve on 8 and 5 and then from one on 11 and 13 with the same
seed, in a MIDI file that sounds at the right pitches.

Ledger: `docs/plans/voices-and-chance/ledger.md`

### Slices

| Slice | Title | Rows | Status |
|---|---|---|---|
| M010/S01 | Pitch is chosen from a sieve | VC25, VC26, VC27, VC39, VC28 | done |
| M010/S02 | Notes have length and loudness | VC29, VC30 | done |
| M010/S03 | The example engine plays pitches | VC31, VC40 | done |

### Definition of done

**M010/S01**

- [x] The design settles, and the owner approves before code: how an origin is written, how a member of a sieve is numbered, and what a sieve with no member in range means
- [x] A law or a cycle chooses from the members of a pattern within the lane's range
- [x] Two ways of writing one sieve give the same notes
- [x] A sieve on 11, 13, 17, 19 and 23 can be chosen from, without listing its period
- [x] A law in a passage can draw as it would in another passage, so one line can be heard in two sieves
- [x] What is said of Xenakis's practice has been checked against a published source, or is not a case

**M010/S02**

- [x] A lane can give its notes lengths, and one that does not is unchanged
- [x] A lane can declare a range of loudness and choose from it, and the design says how that stands beside accents
- [x] An engine declares both, and refuses what it lacks

**M010/S03**

- [x] Pitches, lengths and dynamics are written to MIDI, and one finer than a semitone sounds at its pitch
- [x] What the engine cannot write is refused
- [x] A hit in the JavaScript module says its voice, step, length and dynamic, drawn or not
- [x] The owner has heard the demo

### Validation

Every token, run on `d4da990` with a clean tree.

| Token | Result |
|---|---|
| `format` | exit 0 |
| `doc-discipline` | exit 0 |
| `unit` | exit 0: 100% tests passed out of 314 |
| `asan` | exit 0: 100% tests passed out of 314 |
| `gcc` | exit 0: 100% tests passed out of 314 |
| `wasm` | exit 0: 100% tests passed out of 315 |
| `fixtures` | exit 0: tests/fixtures/euclid.json is up to date tests/fixtures/sieves.json is up to date |
| `schema` | exit 0: check_schema: 43 examples, 33 documents and 1858 cases checked |
| `conformance` | exit 0: run_conformance: 1858 cases passed, and 57 specs of the guide compare_command: 1933 cases agree |
| `examples` | exit 0: 100% tests passed out of 1 |
| `random` | exit 0: compare_random: 12000 specs, 0 differ; 4125 performs, 2863 malformed, 1570 missing-capability, 1160 unknown-name, 1070 circular-name, 439 invalid-argument, 400 unsupported, 347 passage-length, 26 period-too-long |
| `guide` | exit 0: ℹ pass 45 ℹ fail 0 |

CI has not run on these commits, and the branch has not been pushed. The push that opens the pull request runs it, on Linux, macOS
and Windows.

### To look at twice

- **Nothing plans to teach lengths and dynamics in the guide.** M012/S03 of the guide's ledger covers scales alone. Whether it takes them in is
  the owner's to decide.
- **No case can say how long a note really sounds.** The design says that a lane's next hit cuts a note (§3.11), but a result gives the
  length as written. The example engine's own tests check the cut. Another engine could get it wrong and pass every case.
- **The owner heard the demo as a plain synthesizer rendering** of the MIDI file, made for the purpose from the file read back. It has not been
  tried here in a DAW, where an instrument whose pitch bend is not set to 2 semitones will sound out of tune. `docs/command.md` says so.
- **For S02 the library was written before the cases were run on it**, so they were not seen to fail on it first, as the plan asks. Their expected
  values come from a model that uses neither evaluator, and the Python evaluator was then written without sight of the library.
- **The example engine now takes a tuned drum in any unit.** It took semitones alone. No row asks for it. It comes of writing pitch in one way.
- **The refusals were reworded after the reader**, and no new reader has tried the new words. A key in the wrong place, such as `scale` in a
  lane, still says only that it is not allowed.
- **A melodic lane that forgets its `origin` is a valid spec**, of a tuned drum. `midi-engine` then says that its pitch has no origin.
- **Versions 5 and 6 are in no release.** `docs/library.md` tells a reader to fetch `v4.0.0`, which has neither. The tag there is to be raised when
  the next release is made.

### Traceability

- `3c7e978` Plan M010: a sieve as a scale, notes with length and loudness, melodic MIDI — M010/S01
- `ac1c6f2` M010/S01: A pattern can be the scale a lane's pitches come from — M010/S01; VC25, VC26, VC28, VC39
- `c729c81` M010/S01: The programs and the README show a lane that plays notes — M010/S01; VC27
- `0ef6752` M010/S02: A lane can say how long its notes last and how loud they are — M010/S02; VC29, VC30
- `9177dd3` M010/S02: The programs and the README show length and loudness — M010/S02
- `181fd55` M010/S03: The example engine writes melodies — M010/S03; VC31
- `cf24612` M010/S03: A hit in JavaScript says its voice, step, length and dynamic — M010/S03; VC40
- `d4da990` M010/S03: A reader wrote a melody, and the owner heard the demo — M010/S03

**Untraced commits:** none.

## Decisions

The contents of `M010-decisions.md`.

### 2026-12-27 — planning M010

- **Decision:** one design covers the three slices — **Why:** a pitch, a length and a dynamic are declared and chosen in one way.
- **Q:** Is the design approved: an origin is a note's name, `from` makes a sieve the scale, numbers then count its members with 0 the first at or above the origin, lengths and dynamics are lists like `voices`, and a number the sieve
  lacks is refused? — **A:** Approve.
- **Q:** Should a law be able to draw as if it stood in another passage, by an optional `like`? It goes beyond the ledger. The vision expected one seed to keep a line's shape from one sieve to the next, and version 5 does that only within one passage.
  — **A:** Add `like`, as recommended. `VC39` and a line of S01's definition of done hold it.
- **Q:** What happens when a note is longer than the gap to the next in its lane? — **A:** The next note cuts it, as recommended.
- **Q:** Should the JavaScript module's hits say their voice, step, length and dynamic? — **A:** Yes, in M010, as recommended. `VC40` and a line of S03's definition of done hold it.
- **Decision:** nothing in M010 says what Xenakis did — **Why:** the ledger allows a claim checked against a published source or none, and the language does not need one.
- **Deferred:** whether the demo sounds right waits at `M010/S03` task 3 — **Why:** only the owner can say.

### 2026-12-27 — executing M010/S01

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

### 2026-12-27 — executing M010/S02

- **Decision:** lengths and dynamics have a section of their own, §3.11, after the laws. — **Why:** the plan put it after §3.9, which would have renumbered §3.10, and the code, the cases and the pages cite that.
- **Decision:** a result gives the `length` and the `dynamic` of each hit, and no list of what the lane declares. — **Why:** the lists are in the document, and the hits say all that is played.
- **Decision:** an accent and a dynamic are both given, and the language says only that of two hits with the same mark the accented one is louder, and that the stronger of two levels is no softer. — **Why:** more would put one engine's loudness into the language.
- **Decision:** a length in a result is as the lane lists it, and is not cut where the next hit comes sooner. — **Why:** what sounds next can lie in another entry, and only an engine that plays in order knows it.
- **Decision:** `needs` and `check` ask for `lengths` and `dynamics` at the `play`, whether or not anything chooses. — **Why:** every hit of such a lane has one.

### 2026-12-27 — executing M010/S03

- **Decision:** a lane of notes that chooses among voices has a channel for each voice, as a tuned drum has, and still sounds as one line. — **Why:** a voice is another sound, and MIDI gives a channel one.
- **Decision:** the example engine holds a note for one pulse of its lane where the lane gives no lengths. — **Why:** the language leaves it to the engine, and a drum's short hold would make a melody of clicks.
- **Decision:** `--note` and `--tuned` are refused for a lane of notes. — **Why:** the spec says which notes they are, and an option that did nothing would mislead.
- **Decision:** the engine now takes a tuned drum in any unit too, with the pitch wheel. — **Why:** the same code writes both, and it had refused what it can now play.
- **Decision:** the engine picks a General MIDI sound from a melodic lane's name, a piano for any other. — **Why:** as it guesses drums, and a DAW replaces it.
- **Decision:** the refusals for a scale that is not an object, for a voice, a length or a mark that the lane does not list, and for a lane that lists none, now say what to do. — **Why:** a reader who had only the README made these mistakes on purpose, and the sentences did not help.
- **Q:** The owner hears the demo, `examples/pieces/two-fields.json`: does it sound right? — **A:** "the demo sounds right, close the slice"
