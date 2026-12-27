---
class: gated
---

# M010 — design: a sieve can be a scale

**Slices:** `M010/S01` to `M010/S03` in `docs/plans/voices-and-chance/ledger.md`
**Classification:** architectural. It adds a schema version, notes that stand at a stated pitch, two more things a hit can be given, and an engine
that writes melody.
**Review:** approved 2026-12-27, with `like` and the JavaScript hits added at the owner's choice. See `M010-decisions.md`.

One design covers the three slices, since a pitch, a length and a dynamic are declared and chosen in one way.

## Writing it

```json
{"schemaVersion": 6, "seed": 7, "meter": "4/4",
 "ensemble": {"lanes": {"cello": {"pulse": "1/16",
   "pitch": {"unit": "1/24 octave", "origin": "C3", "range": [-24, 24]},
   "lengths": ["1/8", "1/4", "1/2"],
   "dynamics": ["mf", "pp", "ff"]}}},
 "patterns": {
   "field_a": {"union": [{"residue": [8, [3, 4]]}, {"residue": [5, [1]]}]},
   "field_b": {"union": [{"residue": [11, [0, 3, 4]]}, {"residue": [13, [1, 6]]}]}},
 "passages": {
   "A": {"statements": [
     {"play": {"lane": "cello", "pattern": {"residue": [1, [0]]}}},
     {"law": {"lane": "cello", "keep": "1/8", "again": "repeat"}},
     {"law": {"lane": "cello", "pitch": "any", "from": {"ref": "field_a"}, "again": "repeat"}},
     {"law": {"lane": "cello", "length": {"1/8": 3, "1/2": 1}, "again": "repeat"}},
     {"dynamic": {"lane": "cello", "cycle": ["pp", "mf", "ff"]}}]},
   "B": {"statements": [
     {"play": {"lane": "cello", "pattern": {"residue": [1, [0]]}}},
     {"law": {"lane": "cello", "keep": "1/8", "again": "repeat"}},
     {"law": {"lane": "cello", "pitch": "any", "from": {"ref": "field_b"}, "again": "repeat"}}]}},
 "arrangement": [{"passage": "A", "bars": 8}, {"passage": "B", "bars": 8}]}
```

`play` still says when, and nothing below changes that. A lane that uses none of this is written, played and given as before.

## S01: pitch

**An origin is a note's name.** `"origin": "C3"` puts step 0 at that note. The name is a letter from `A` to `G`, then nothing, `#` or `b`, then an
octave from 0 to 9. `C4` is middle C, since makers of instruments differ on that and the language must not. `C#3` and `Db3` are one note. How many hertz a
note has is the engine's tuning, as tempo is. Without an origin a lane is a tuned drum, as in version 4.

**`from` makes a sieve the scale.** It is a pattern expression, counted in steps from the origin and not in pulses. Its **members** are the steps in the lane's
range that the pattern contains. It stands beside `lane` in a `pitch` statement or in a law for `pitch`, and the numbers there then count members and not steps:

- **Member 0 is the lowest at step 0 or above**, member 1 the next above it, and member −1 the next below member 0. It is how degrees of a scale are counted.
- `{"pitch": {"lane": "cello", "from": {"ref": "field_a"}, "cycle": [0, 2, 1, -1]}}` plays four degrees in turn. In `field_a` they are the steps 1, 4, 3 and
  −4. With `field_b` in its place they are 0, 3, 1 and −7: the same figure in the other scale. `where` and `else` take members likewise.
- `{"law": {"lane": "cello", "pitch": {"0": 5, "2": 1}, "from": …}}` weighs members.
- `"pitch": "any"` in a law draws from every member alike or, without `from`, from every step in the range.

**What does not work out is refused, and never bent to fit.** A sieve with no member in range is an `invalid-argument` at `from`. A member the sieve does not have within
the range is one where that number stands. The other choices, to wrap round or to take the nearest, would play a note nobody wrote.

**Only what a sieve contains counts, and not how it is written.** Two ways of writing one sieve give one result. The result has steps, for a law
the weight of each. So an engine that plays version 5's laws for steps needs nothing new to play a sieve.

**A sieve is asked, not listed.** Whether step *n* is in a pattern follows from its parts: a residue asks the remainder, a union asks each part. The range is all that
is looked through. So the sieve on 11, 13, 17, 19 and 23, whose period is 1,062,347, has 15 members in a range of 49 steps and costs no more than a small one. `from` adds
nothing to the lane's period.

**Nothing here claims to be Xenakis's practice.** The examples use sieves, and no case or page says he wrote them so.

### The same line in another scale

A draw depends on the passage's name, so passages A and B above draw two unrelated lines. The vision hoped for one line whose harmony turns. In the
prototype, over 4,000 draws, the two lines have a likeness (correlation) of 0.02. If B drew as A does, it would be 0.99, with notes on average 1.5 quarter tones apart:

| | The first notes, in quarter tones from C3 |
|---|---|
| A, in `field_a` | −14 −19 −20 −24 20 1 20 4 20 21 1 −12 |
| B drawing as A, in `field_b` | −18 −18 −20 −22 19 1 19 4 22 22 1 −11 |
| B by itself, in `field_b` | 11 3 3 −18 −8 6 4 −12 22 1 11 22 |

So a law in a passage may have one more key: **`"like": "A"`** draws as if the law stood in passage A. It changes the name that goes into the key and nothing else, so every kind
of law can have it. The owner chose to add it to the ledger, as `VC39`.

## S02: length and loudness

**Both are declared as voices are:** a list of what the lane uses, the first being its ordinary one.

- `"lengths": ["1/8", "1/4", "1/2"]`: fractions of a whole note, each above 0 and all different.
- `"dynamics": ["mf", "pp", "ff"]`: from the eight marks `ppp`, `pp`, `p`, `mp`, `mf`, `f`, `ff` and `fff`. This list is the range that the lane declares. The marks are named by the
  language, so that two engines agree which is louder. How loud each is belongs to the engine.
- **`length` and `dynamic` are statements like `voice`**, with `cycle`, or `where` and `else`, and kinds of law with weights. Everything §3.8 and §3.10 say of voices holds for them.
- In a law, a length is a key, so it is written reduced: `"1/8"` and never `"2/16"`.

**A lane is one line.** A note lasts its length, or until the lane's next note that sounds. Its length may run past a break, or past the end of an entry, and is cut at the end of the
piece. Two notes at once are two lanes. The other choice, to let notes of a lane overlap, needs every engine to hold several notes a lane, each at its own pitch.

**An accent is a stress upon a dynamic.** Both are given. An accented hit is louder than an unaccented one of the same mark, and nothing says how it compares with another mark. Accents
stay the way to stress a drum. Ghost notes can now be a `pp` as well as a `keep`.

## What a performance gives

- A lane with an `origin`, `lengths` or `dynamics` gives what it declares, whether or not a statement chooses: `unit`, `origin` and `steps`; `lengths`; `dynamics`; a value for each hit. Where nothing
  chooses, each hit has the ordinary one: step 0, or the first of the list. Voices and tuned drums stay as they are, and say nothing until something chooses.
- Where a law draws them, the lane gives the law with its weights, and no value for each hit, as for voices.
- `origin` is given with a sharp where it needs one, so `Db3` is `C#3`. A length is reduced.
- In C++, `hitAt` and `hitsOf` also give the length and the dynamic, `PerformedLane` the origin in semitones from middle C, and none of it allocates on the audio thread.

## What an engine declares

Version 6 of the declaration:

- in `pitch`, `notes`: `["C0", "G9"]`, the lowest and the highest note the engine can play. Without it, it plays no lane with an origin. `units` and `range` may be left out, and then mean no limit;
- `lengths` and `dynamics`, each true or false, and false when absent;
- `length` and `dynamic` among `laws`.

A lane with an origin is compared with `notes`, and not with `range`, which is about a drum's own sound. The new refusal names are `pitch-origin`, `lengths` and `dynamics`. Beyond `notes`, the refusal is
`pitch-range`, with the lane's end and the furthest step that the engine's notes allow there. A `play` tells of these, since the declaration alone needs them.

## S03: the example engine

- **A lane with an origin has a MIDI channel of its own**, and a pitch between two semitones is the nearest note with pitch bend, over the 2 semitones that synthesizers start with, which is also sent. A quarter
  tone is exact. Any unit can be written, within a fortieth of a cent, which is MIDI's own step.
- Channel 10 stays the drums', so there are 15 for tuned sounds and melodic lanes together, and more are refused, as today.
- Lengths become note lengths, with the cut above. A mark becomes a velocity, and an accent raises it.
- **What bend cannot do:** a note still fading when the next begins on its channel is bent with it. A sound with a short release hides this. The page says so.
- **The demo:** a cello of quarter tones over a drum, in `field_a` and then in `field_b`. **The owner hears it before the slice is closed.** That is the one planned pause.

## The JavaScript module

Each hit it gives also has the voice, the step, the length and the dynamic it takes, drawn or not, wherever its lane gives them. The owner chose to add this, as `VC40`.

## Versions and refusals

Everything here is read from `schemaVersion` 6. In an earlier version `origin`, `lengths`, `dynamics`, `from`, `like` and the two statements are refused, with a sentence that names version 6. Every case
that performs gives the same result with its version raised to 6.

| Refused | At |
|---|---|
| An origin that is no note's name | `origin` |
| A length that is not a fraction above 0, a mark that is not one of the eight, or either twice | that item |
| `from` without a choice of `pitch`, or `"any"` for anything but `pitch` | the statement |
| `like` at the root, or naming no passage of the document | `like` |
| A choice of a length or a dynamic that the lane does not declare | that item |
| No member in range, or a number the sieve does not have there | `from`, or that number |

## Checked by

- Cases with expected values from a script that uses neither evaluator, as for M009, and a Python evaluator written from the design, schemas and cases alone. Each wrong reading that passes every case becomes a case.
- Random specs with everything here, the two evaluators compared.
- Random sieves: the members found by asking are those found by listing the period, and two ways of writing a sieve give one result.
- The MIDI file read back: each note's pitch from its number and bend, its length, and which of two notes is louder.
- A reader who has not seen the repository writes a melody from the README alone.

## Left out

- **An operator that changes moduli within a passage** is M011's. Here each passage has its own sieve.
- **Chords in one lane, and glissandi**, as the vision says.
- **The guide's chapters** are M012/S03 in the guide's ledger.
