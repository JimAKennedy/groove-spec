---
class: gated
---

# Voices, chance and pitch — vision

Status: current (2026-12-28). The owner approved it on 2026-12-25.

**Input document for `/jk:assess`.** It says what is to be added to the language, for whom, and what must
not change for someone who only writes drums. The syntax shown is a proposal, to be settled in the
design of the slice that builds it.

## The principle

**A drum rhythm stays as simple as it is today, and everything else is something you add to one.**

The language grows in steps, and each step starts from a spec that already works:

| Step | What you add | What it is for |
|---|---|---|
| 1. Drums | nothing | kick, snare and hats, as now |
| 2. Voices | a few sounds for one lane | open and closed hats, low and high toms, a tuned tom |
| 3. Chance | a seed, and how likely things are | hats that vary, ghost notes, clouds of hits |
| 4. Pitch | a scale made by a sieve | Xenakis: pitch fields whose moduli change |

Nobody has to read about a later step to use an earlier one.

## Who it is for

- **Someone writing drums.** They should not be able to tell that steps 2 to 4 exist unless they look.
- **Someone with a drum machine** whose instruments each have several sounds, or can be tuned a little.
- **Someone exploring stochastic music** in the manner of Xenakis. First, the owner of this repository.

This changes what `docs/plans/language-v1/vision.md` put out of scope: pitch, and loudness beyond accents.
It brings part of that document's GS6, on laws, forward.

## Step 1: what is promised to a drum spec

Each promise is a test, not an intention.

| Promise | Test |
|---|---|
| Every spec that plays today plays the same | Every existing conformance case passes unchanged |
| Moving to the new version changes nothing by itself | Every case that performs gives the same result with its `schemaVersion` raised to 4 |
| A drum spec needs nothing new from an engine | `groovespec needs` gives the same declaration for every existing case |
| A drum result has nothing new in it | A lane that uses no new construct has no new field in its result |
| The drum chapters need no later idea | A test refuses any construct from after version 3 in a spec, exercise or answer of the drum path |

## Step 2: one drum, several sounds

A lane may name its sounds, in order from low to high:

```json
{"schemaVersion": 4,
 "ensemble": {"lanes": {
   "hat":  {"pulse": "1/16", "voices": ["closed", "half", "open"]},
   "toms": {"pulse": "1/16", "voices": ["low", "mid", "high"]}}},
 "statements": [
   {"play": {"lane": "hat", "pattern": {"euclid": [8, 16]}}},
   {"voice": {"lane": "hat", "where": [{"use": "open", "in": {"residue": [16, [14]]}}], "else": "closed"}},
   {"play": {"lane": "toms", "pattern": {"euclid": [5, 16]}}},
   {"voice": {"lane": "toms", "cycle": ["low", "low", "high"]}}]}
```

- **`play` still says when, and only `voice` says which.** Without the `voice` statements this is a drum spec that
  works, apart from its unused names.
- **`where`** picks by position, the first match winning, as accent levels do. **`cycle`** gives the hits
  the listed voices in turn.
- A lane that can be tuned declares steps in place of names: `"pitch": {"unit": "1/12 octave", "range": [-3, 3]}`.
  With no origin, 0 is the drum's own sound, so a limited pitch variation needs no notes or keys.
- **The engine decides what a voice sounds like,** as it does for a lane. The example engine takes
  `--note hat.open=46`. An engine that has fewer voices than a lane declares refuses the spec, with the number.

The same statement serves steps 3 and 4. Going from a drum machine to a pitch field changes how a lane is
declared, and what chooses from it, and never how a rhythm is written.

## Step 3: chance that can be repeated

```json
{"schemaVersion": 5, "seed": 7,
 "meter": "4/4",
 "ensemble": {"lanes": {"hat": {"pulse": "1/16", "voices": ["closed", "open"]}}},
 "passages": {
   "A": {"statements": [
     {"play": {"lane": "hat", "pattern": {"euclid": [16, 16]}}},
     {"law": {"lane": "hat", "keep": "3/4", "loop": {"bars": 2}, "again": "redraw"}},
     {"law": {"lane": "hat", "voice": {"closed": 7, "open": 1}, "loop": {"bars": 2}, "again": "repeat"}}]}},
 "arrangement": [{"passage": "A", "bars": 8}, {"passage": "A", "bars": 8}]}
```

**`play` says where hits may fall, and a law says how many of them do.** A pattern is still a set, as the
language design requires. Ghost notes are a pattern with a small `keep`. A Poisson cloud is every pulse of a fine
grid with a very small one. So a lane with a law still has a repeating pattern beneath it.

### Repeat or redraw is always written down

Decided by the owner on 2026-12-25: a repeated passage has an explicit option to repeat consistently or to redraw.

| Key | Meaning |
|---|---|
| `"again": "repeat"` | Each time the passage plays, the same outcome |
| `"again": "redraw"` | Each time the passage plays, a new outcome |
| `"loop": {"bars": 2}` | Within one playing, draw two bars and play them round. Without it, the draw goes on for as long as the passage |

- **`again` is required on every law in a passage.** Leaving it out is refused, with a sentence that names both choices.
  There is no default to discover by ear.
- It belongs to each law, so the example's hits vary the second time while the pattern of open hats stays.
- `statements` at the root have no passage to play again, so `again` is refused there. `loop` says whether the rhythm
  comes round.
- **A redraw is still fixed by the seed.** It counts how many times this passage has played, so adding another passage
  elsewhere in the arrangement does not change it.

### The same everywhere

The same spec and seed give the same hits in every engine, and playback can start anywhere. So:

- A draw depends only on the seed, passage, lane, kind of law, pulse, and with `redraw` which playing it is.
- The generator is defined by the language, and the arithmetic is on whole numbers. Weights are whole numbers and
  `keep` is a fraction. A bell curve is a list of weights, since its formula can round differently on two machines.
- Conformance cases state exact results. Tests over many seeds then check that a law is followed. This replaces the
  sentence in §1 of the language design that would test laws over many seeds alone.
- `seed` is required when there is a law, and an unused seed is allowed. The command can take another, to try a few.

## Step 4: pitch from sieves

```json
{"schemaVersion": 6, "seed": 7,
 "meter": "4/4",
 "ensemble": {"lanes": {"cello": {"pulse": "1/64",
   "pitch": {"unit": "1/24 octave", "origin": "C3", "range": [-24, 24]}}}},
 "patterns": {
   "field_a": {"union": [{"residue": [8, [3, 4]]}, {"residue": [5, [1]]}]},
   "field_b": {"union": [{"residue": [11, [0, 3, 4]]}, {"residue": [13, [1, 6]]}]}},
 "passages": {
   "A": {"statements": [
     {"play": {"lane": "cello", "pattern": {"residue": [1, [0]]}}},
     {"law": {"lane": "cello", "keep": "1/16", "again": "repeat"}},
     {"law": {"lane": "cello", "pitch": {"from": {"ref": "field_a"}}, "again": "repeat"}}]},
   "B": {"statements": [
     {"play": {"lane": "cello", "pattern": {"residue": [1, [0]]}}},
     {"law": {"lane": "cello", "keep": "1/16", "again": "repeat"}},
     {"law": {"lane": "cello", "pitch": {"from": {"ref": "field_b"}}, "again": "repeat"}}]}},
 "arrangement": [{"passage": "A", "bars": 8}, {"passage": "B", "bars": 8}]}
```

- **A sieve is the scale, and not the melody.** The pattern language is used as it is, counted in steps of pitch
  rather than pulses. Something else picks from it: a law, or a `cycle` of its members.
- **Changing moduli starts as one sieve in each passage,** which needs no operator. An operator comes later, and must
  say what happens to a remainder the new modulus has no room for: dropped, wrapped or refused.
- **Pitched notes need a length,** which drums do not. A lane may give one, and a lane that does not is unchanged.
- **Dynamics** are a third thing to choose, from a range the lane declares. Accents stay as they are, and stay
  the way to stress a drum.
- **Timbre is `voices`:** bowed, plucked and struck are names like any others. A lane that needs both pitch and
  timbre may declare both.
- A sieve of many moduli has a very long period: 11, 13, 17, 19 and 23 together have one of 1,062,347, beyond the
  library's default limit. Whether a number is in a sieve can be answered without listing the period, and should be.

## The guide

The guide is planned as M006 and M007 in `docs/plans/guide/ledger.md`, and its page does not exist yet. It gains
**paths**, so that a reader always knows which step they are in:

| Path | Holds | Says at its start |
|---|---|---|
| **Drums** | Chapters 1 to 11 as planned | "Everything here is for drums. You need nothing else." |
| **One drum, several sounds** | Voices, tuning, and a drum machine from its manual to a spec | "You know the drum path. This adds a choice of sound." |
| **Chance and sieves** | Laws, repeat and redraw, pitch fields, and a piece | "This goes beyond drums." |

- **Drums come first and are published first.** The later paths are not needed to finish the drum path.
- **Each later chapter starts from a drum spec** the reader has met, and shows what the addition changes. An example
  says which path it needs.
- The chapter on voices takes one drum machine's instruments and their options, writes them as lanes, and maps them
  to MIDI notes.
- The chapter on chance plays one passage twice with `repeat` and with `redraw`, side by side on the grid.

**Tests that keep it clear,** beside those the guide already has:

| What could go wrong | What fails |
|---|---|
| A drum chapter comes to depend on a later step | A construct from a later step in any of its specs |
| A chapter is on no path, or an example does not say its path | A check over every chapter |
| A chapter on voices or chance no longer builds on a drum spec | Its first spec, with the additions taken out, must perform and give the same onsets as the drum spec it names |
| The page shows later controls to someone writing drums | A browser test: with a drum spec, the page shows no seed, voice or pitch control |
| `repeat` and `redraw` are described wrongly | The chapter's own example, run by both evaluators: two playings equal with one, different with the other |

## Proposed milestones

Numbers continue from the guide's ledger.

| | Outcome | Holds |
|---|---|---|
| **M008** | One drum can have several sounds | Version 4: `voices`, tuning steps, `where` and `cycle`, capabilities, the example engine, and the promises to a drum spec |
| **M009** | A rhythm can vary, and vary the same way everywhere | Version 5: `seed`, the generator, `keep`, weights over voices, `loop` and `again` |
| **M010** | A sieve can be a scale | Version 6: pitch with an origin, note lengths, dynamics, choosing from a sieve, long periods and melodic MIDI |
| **M011** | A field can change as it plays | Version 7: changing moduli within a passage, density over a span, and a grid of densities by lane and section, as in *Achorripsis* |
| **M012** | Anyone can learn the later steps | The guide's second and third paths |

Each is useful without the next. M008 has no chance in it, so the new shape of a result is tested where its answers can
be worked out by hand.

**M008 also takes two repairs** that later work leans on: random specs compared between the two evaluators in CI,
and a title and notes in a document, which are refused today.

**Against the guide's own milestones.** The language work of M008 runs beside M006. The chapters of the later
paths need the page, so they are a milestone of their own, M012, in the guide's ledger: a milestone lands on one branch,
and M008 to M010 need not wait for a page. Until then the README teaches each construct. M006 gains the paths and the test
that keeps the drum path to drums.

## Out of scope

- Random walks, and Markov movement between passages. Both need memory of what came before; the reserved name
  `transition` stays reserved.
- Glissandi, and more than one hit of a lane on one pulse.
- Any sound. An engine maps voices and pitches, as it maps lanes.
- Poly's support, which belongs in Poly's ledger.

## Decided by the owner

- 2026-12-25: groove-spec is extended, rather than a second language made above it.
- 2026-12-25: a repeated passage says explicitly whether it repeats or redraws.
- 2026-12-25: the guide must always make clear how to write drums alone, and how to add limited pitch variation for a
  drum machine, and tests must hold it to that.
- 2026-12-25: the milestones and their order are as proposed.
- 2026-12-25: `again` is required, and leaving it out is refused.
- 2026-12-25: the language work of M008 runs beside the guide's M006.

## Evidence so far

Measured on 2026-12-25 in a throwaway prototype, kept out of this repository:

- Keeping 3 in 320 of the pulses in cells of 64 gives the counts a Poisson law of mean 0.6 predicts. Scaled to
  196 cells: 107.6, 64.5, 19.6, 3.8 and 0.5 cells with none to four hits, against 107.6, 64.5, 19.4, 3.9 and 0.6.
- With one seed, a line drawn from a sieve on 8 and 5 and again from one on 11 and 13 keeps its general contour while its
  pitches change.
- The two evaluators were given 12,000 random specs. They differed on 16, each a period beyond the C++ library's
  own limit, which the language allows.

What is said here of Xenakis's practice was first written from memory. It has since been checked: changing moduli in
[Besada (2022)](../../references.md#ref-besada-2022), and the grid of densities and the Poisson law of *Achorripsis* in
[Gibson (2023)](../../references.md#ref-gibson-2023). The [Xenakis studies](../../../examples/xenakis-studies/README.md) have the details.
