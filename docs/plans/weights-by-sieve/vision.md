---
class: gated
---

# Weights by sieve, and sieves that count from a note: a proposal

Status: proposed (2026-12-31). The owner answered its four questions on 2026-12-31 (*Decided*, below).

**Input document for `/jk:assess`.** It proposes two additions to `docs/language-design.md`, in §3.9 and §3.10.
Details of the syntax are settled in the design of the slice that builds each.

## The first addition, in one example

A flute draws from the white notes, and C, E and G are twice as likely as the others. Proposed:

```json
{"law": {"lane": "flute", "from": {"ref": "white"},
         "pitch": {"where": [{"weight": 2, "in": {"ref": "c_major_triad"}}], "else": 1}}}
```

Version 8 can say this only by counting the members of the scale and giving a weight to each. For three octaves from C4:

```json
{"law": {"lane": "flute", "from": {"ref": "white"},
         "pitch": {"0": 2, "1": 1, "2": 2, "3": 1, "4": 2, "5": 1, "6": 1, "7": 2, "8": 1, "9": 2, "10": 1,
                   "11": 2, "12": 1, "13": 1, "14": 2, "15": 1, "16": 2, "17": 1, "18": 2, "19": 1, "20": 1, "21": 2}}}
```

Both draw the same notes, since this lane starts on C.

## The second addition, in one example

A cello that starts on E1 draws from the same white notes, over a chord of D minor. Proposed:

```json
{"law": {"lane": "cello", "from": {"ref": "white"}, "origin": "C4",
         "pitch": {"where": [{"weight": 2, "in": {"ref": "minor_triad"}, "origin": "D4"}], "else": 1}}}
```

In version 8 a sieve counts from the lane's own first note. So its author must know that `white` is turned by −4 for this lane, by −11 for
one on B3, and the triad by −2. With an `origin` one `minor_triad` serves every minor chord, and every lane.

## Why

**The project's own rule is broken here.** "Keep the formula: computed onsets never replace the expression they came
from." The triad is a sieve. The list above is what somebody computed from it, and the triad cannot be read back out of it.

**It is what people ask for.** A brief for a piece asks for some notes of a chord to be twice as likely as the rest. A
person or a model that writes the spec must turn it into numbers, lane by lane, since each lane has its own origin and range.

**What that costs**, measured with both additions on a trial piece of five chords for six pitched lanes and percussion:

| | Version 8 | Proposed |
|---|---|---|
| Laws with unequal pitch weights | 90 | 90 |
| Weights written in them | 2,817, from 18 to 43 a law | 180, two a law |
| Size of those laws, without white space | 33,600 bytes | 16,674 bytes |
| Turns of a sieve written in laws for pitch | 100 | none |
| Size of the whole spec, without white space | 118,128 bytes | 101,191 bytes |

**A mistake there is silent.** One weight in the wrong place is still a valid spec. It plays, and no check can say that it is
not what was meant. But the trial did not find such mistakes, so this is no reason for the change (see *What the trial showed*).

## The rule for weights

In a law, `pitch` may be an object with exactly `where` and `else`, as a `voice` statement has them (§3.8), but with
`weight` in place of `use`:

- **`where`** is a list, not empty, of objects with `weight`, an integer of at least 0, `in`, a pattern expression, and optionally `origin`.
- **`in` counts steps**, from step 0 or from its `origin`, as `from` does. It does not count members of the scale.
- **The steps in question** are those of the lane's range that `from` contains or, without a `from`, all of them.
- **Each takes the `weight` of the first item whose `in` contains it**, and that of `else` where none does. `else` must be there.
- **`where` never adds a step.** A step of `in` that is not in the scale has no effect, and an `in` that contains none of the scale's steps is allowed.
- **What follows is as it is now.** The result is a weight for each step, and the draw is made from those weights as §3.10 says. So
  the key, the order and the choice do not change, and a law written either way draws the same steps from the same seed.
- **The sum** must be above 0 and at most 2147483647, as now. With a `then` that must hold for each scale.
- **With `then`** (§3.9) the `where` is read anew against each scale. As `in` counts steps, C, E and G stay C, E and G when the
  scale changes. Weights by member stay with the member instead, so both forms have a use.
- `{"where": …}` cannot be mistaken for weights by step, since those have only integers as keys.

`"pitch": "any"` and weights by step or member stay as they are. `"any"` is what `where` gives when every weight is the same.

## The rule for origins

`origin` may stand beside `from` in a `pitch` statement and in a law for `pitch`, in an item of their `then`, and beside `in` in an item of the
new `where`. It is a note, written as a lane's `origin` is (§3.9).

- **It says where the pattern's 0 lies.** Without it that is the lane's step 0, as now. With it, step *k* of the lane is in the sieve when the pattern contains
  *k* + *d*, where *d* is how many of the lane's units the lane's own origin lies above the note.
- **It counts in the lane's unit.** A sieve modulo 12 is an octave for a lane in semitones, and half of one for a lane in quarter tones, as it is now.
- ***d* must be a whole number**, else the `origin` is refused, and never rounded. A lane in thirds of a tone has no step on some notes.
- **The lane must have an `origin`.** A drum tuned round its own sound has no note to measure from, so there it is refused.
- **What stands nearest holds.** An item of `where` or `then` with none takes that of the law or the statement, and that one, with none, the lane's.
- **Members are numbered as now**, from the lane's step 0 up. An `origin` moves the sieve and not the numbering.
- **A law with no `from`** may have one when it has a `where` to use it, and otherwise it is refused, since it would say nothing.

A pattern stays a set of whole numbers, which a rhythm can use too. That is why the note stands where the sieve is used, and not under `patterns`.

### What else they touch

| Part | Change |
|---|---|
| Version | `schemaVersion` 9, and release 9.0.0. In a document of an earlier version the new forms are malformed, as they are today |
| Performance (§4.3) | None. It gives the weights by step already, whatever form they were written in |
| Capabilities (§4.1) | No new key. An engine that performs `pitch` laws is given the same weights. The operators in each `in` are counted, after those in `from` |
| Period (§3.5) | None. The period of `in` has no part in the lane's, like that of a `from` |
| Limits | `in` is looked through only over the lane's range, which has its limit already |
| Refusals | The value of `weight` when it is not an integer of at least 0; `where` when it is empty; the law when the sum is out of bounds; an `origin` that is not a note, that the lane cannot measure from, or that has nothing to count |
| Existing documents | None changes |

## Other ways to write it

| | Example | For | Against |
|---|---|---|---|
| **A. `where` and `else`** (recommended) | as above | The words and the rule of first match are in the language already. Any number of groups | A little longer than B |
| **B. A favourite** | `"pitch": "any", "favour": {"in": {"ref": "triad"}, "by": 2}` | Closest to "2x probability of" | One group only, or else a rule for how two of them combine. A new word |
| **C. A mixture** | `"pitch": [{"weight": 7, "from": …}, {"weight": 3, "from": …}]` | Natural in probability: choose a sieve, then a note of it | The weights are not what was asked for. In one octave 7 to 3 is what makes three notes of seven twice as likely, and in another range the numbers differ. It draws other notes than weights do |

B could be added later as a short way to write A. C says something else and is not proposed.

## What it does not do

- **Weights that move.** A brief may ask for that weight to come gradually. The trial piece does that in four steps of two bars, each a passage with
  its own weights, and this proposal would not remove those passages. A `to` and a `span` for a weight, as `keep` has them, would. The
  draw must then be exact with weights that change at every pulse, so its sums outgrow the 32 bits that a choice uses now. It
  deserves a proposal of its own, and form A leaves room for it beside `weight`.
- **Voices, lengths and marks.** Their weights are few and have names, so there is nothing to shorten.

## Decided

By the owner, on 2026-12-31:

1. **The form is A**, `where` and `else`.
2. **A sieve can count from a named note.** The question gave as an example a pattern with an `origin` of its own. The rule above puts the `origin` where the
   sieve is used instead, for the reason given there. It is a slice of its own.
3. **An `in` that contains none of the scale's steps is allowed**, and nothing is said of it.
4. **It is version 9**, released as 9.0.0, and `schemaVersion` stays an integer. A version 8.1 was considered, and turned down. A reader of 8.0.0 would call
   such a document malformed, however it was marked. It answers one of version 9 with "reserved for a later version", as the project's rule on what is
   unknown asks.

## How we would know

1. **Nothing changes.** Every conformance case gives the result it gives now, and an older document gives the same with its version raised.
2. **The two forms agree.** For random scales, ranges, origins and weights, a law in the new form performs exactly as the same law with its weights
   written out and its sieves turned by hand, in both evaluators.
3. **The piece is the same.** The trial piece in the new form gives the same MIDI file, byte for byte. A trial on 2026-12-31 did this with a
   script that turned the new form into weights by member: all 90 laws came out as they had been written, and the file was the same. A second
   trial, with origins too, gave the same weight to every step in all 120 laws for pitch. No evaluator was changed for either.
4. **It helps a writer.** Fresh models are given one brief with a favoured triad, half of them with the version 8 rules and half with the new ones.
   Their weights are compared with the brief. If the new form gives no fewer mistakes, the second reason above falls, and the first must carry it alone.

## What the trial showed

Twenty runs on 2026-12-31, by [a method fixed before the first](trial.md):

| | Version 8 rules | With the new forms |
|---|---|---|
| Claude Opus 5.6, laws right | 60 of 60 | 60 of 60 |
| Claude Haiku 5.5, laws right | 60 of 60 | 48 of 60 |

**The new forms gave no fewer mistakes.** With the version 8 rules there were none to be fewer than. The twelve laws that count as wrong are one whole answer of the small model, which had one wrong bracket and so was not JSON. That is one
run of ten, too few to say that the new forms cause it. No weight and no sieve was wrong in any answer that could be read.

So the claim that a shorter form saves a writer from mistakes has nothing behind it, and the reason that the formula should be kept must carry the proposal alone. The brief was small, with lanes of 24 steps.
Whether mistakes come in with longer ones was not tried.

Two things were counted afterwards, and were not in the method, so they suggest and do not show:

- **The small model gave up the sieve under the version 8 rules.** In 48 of its 60 laws it wrote no scale at all, and listed the steps with their weights. With the new forms it kept the sieve in every law that could be read. The large model always kept it.
- **The models wrote less to get there.** The middle run of five took 1,404 tokens in place of 2,447 for the large model and 4,874 in place of 7,729 for the small one, its reasoning counted in. The laws themselves are not always shorter: the small model's lists of steps were shorter than its sieves.
