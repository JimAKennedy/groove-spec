---
class: gated
---

# Groove spec — vision

Status: current (2026-12-21)

**Input document for `/jk:assess`.** Not a plan: the outcome, the current state
measured rather than assumed, and the decisions an assessment will have to take.
The language itself is described in `docs/language-design.md`; this document
says why it should exist and what order to build it in.

## The principle

**A groove is a document, and an engine performs it.** The document says what the
rhythm is. It does not say how any particular engine makes it, and no engine's
limits decide what it can say.

Today the only complete description of a Poly groove is Poly's own saved state:
a versioned binary layout whose vocabulary is Poly's parameters. It cannot be
read by a person, written by hand, compared by meaning, or played by anything
else.

## What is actually there

Measured against Poly's `main` at its 2026-12-07 commit.

| Piece | State |
|---|---|
| A language design | Written 2026-07-23, archived 2026-09-08, never scheduled |
| A schema | Named in the design, never created |
| A definition of the measurements its goal clauses depend on | `docs/descriptor-spec.md` is cited throughout the design and does not exist |
| Code that computes those measurements | None in Poly's engine |
| A search that finds grooves satisfying a spec | None |
| An engine that can perform fixed patterns deterministically | Yes: Poly |

**So the July design cannot be built in the order it implies.** Its goal clauses
need measurements nobody has defined, and its specs need a search nobody has
written before they make a sound. The part that needs neither is the pattern
language, and that is where this programme starts.

**The engine has caught up elsewhere.** Since July, Poly has gained
`responseSourceLane`, `timelineSourceLane` and `subdivisionProfile`. Two of the
design's planned relationships now have something to compile to.

### The test that shaped this document

The opening of Xenakis's *Psappha* is a percussion rhythm defined by a formula: a
40-pulse sieve with 27 onsets, a second layer that is its complement, and a third
that is the complement one pulse later. It was rendered through Poly's engine
over three cycles. (The formula still has to be checked against a published source
before it becomes a conformance case; its period and onset count already agree.)

| Layer | Entered as | Result |
|---|---|---|
| Sieve | fixed pattern | exact |
| Delayed complement | fixed pattern | exact |
| Complement | derived with `kotekanSourceLane` | 75 of 120 steps wrong |

The engine can play this music. What failed was *saying* it: the first two layers
had to be flattened to lists of hits, and the relationship between the layers was
lost. The third failed because Poly derives a complement from the source lane's
Euclidean settings even when that lane plays a fixed pattern.

## Vision

A person can write a rhythm down as a short document that states its structure,
hand it to any engine that supports it, and hear the same rhythm every time. Two
people can compare two such documents and say whether they mean the same thing.

## Who it is for

**First, a person or a test writing a spec by hand.** That is the strictest
reader the format will have, and it needs no other software to exist first.

**Second, whoever implements an engine.** Poly is the first. The language is only
standalone if a second engine could be built from the documents and conformance
cases without reading Poly's source.

**Later, a language model turning prose into specs.** This was the July design's
first consumer. It becomes the last, because it is only as good as the language
beneath it.

## What success looks like

- *Psappha*'s opening is written as its formula, with the second and third layers
  stated as relationships to the first, and Poly plays it exactly.
- Every construct has one meaning, given by a definition and a conformance case
  rather than by what Poly happens to do. Even "Euclidean" needs this: three
  common ways to compute it start most rhythms on a different onset.
- An engine that cannot perform a spec says which part and why. It never plays
  something close without saying so.
- Specs that differ only in how they are written are recognised as the same
  rhythm.
- The rules in the next section hold in the first published version, so adding
  Xenakis's other methods later does not break documents already written.

## Rules that keep later work possible

Xenakis is the test of generality here because his methods span the range: exact
formulas, probability laws, and probabilistic change between textures. Version 1
delivers the first and must not rule out the other two.

| Rule | In version 1 |
|---|---|
| Patterns combine by union, intersection and complement, including number classes ("every 8th pulse, starting at 3") | Built |
| The formula is the pattern. The hit list is computed from it and never replaces it | Built |
| Patterns can be named and referred to | Built |
| Engine limits are declared by the engine, never written into the language | Built |
| Events may come from a probability law, and need not fall on a grid | Space reserved |
| Change over time may be probabilistic, with the path fixed by the seed before playback | Space reserved |

"Space reserved" has a testable meaning: a version 1 reader meeting such a
construct reports it as unsupported, rather than as malformed or by ignoring it.

**Two ways to specify a groove.** The July design describes *which grooves are
acceptable* and searches for one. A stochastic piece specifies *the law that
produces the events*. These are different kinds of statement, and the language
needs both. Version 1 needs neither, because a formula fixes its rhythm outright.

## Proposed milestones

### GS1 — A rhythm has a written form with one meaning

The pattern language: schema, a reference evaluator that turns a spec into
onsets, and conformance cases any implementation can run. It covers lanes, a
pulse length, named patterns, the pattern operators and the statement that a lane
plays a pattern, with an optional accent pattern saying which hits are stressed.

**Demo:** the *Psappha* spec evaluates to the published onsets, and its second
layer is written as a complement rather than as a list.

This stands alone: it needs no change to Poly, no measurement and no search.

### GS2 — Poly performs a spec

Poly reads a spec, configures its lanes and reports anything it cannot perform.
This includes the complement defect found above, and the first real capability
declaration (at most 8 lanes and 64 steps per cycle today).

**This lands in Poly's repository with its own ledger.** A milestone lands on one
branch, so a milestone cannot span two repositories.

**Demo:** the GS1 spec plays in a DAW with its accents audible, and a 77-pulse sieve is refused with the
reason.

### GS3 — Lanes relate, and grooves change

The structure and temporal layers of the design: one lane answering or avoiding
another, and processes such as construction and phase shift.

### GS4 — A spec can say what it is aiming for

Measurements get definitions, then the goal clauses that use them. The search for
grooves satisfying a spec belongs to an engine, not to the language.

### GS5 — A spec can state a law

Probability laws as an event source, and probabilistic transitions between
sections. This is where Xenakis's stochastic and Markov work becomes expressible.

## Sequencing

GS1 blocks everything. GS2 depends only on GS1, and should follow it immediately:
**a language with no engine is untested, and a flaw found after GS3 costs more to
fix than one found after GS1.** GS3 depends on GS2, for the same reason. GS4 and
GS5 are independent of each other.

Only GS1 and GS2 are sized to plan now. The rest are here so that GS1 can be
checked against them.

## Out of scope

- **Turning prose into specs.** The July compiler design stays archived in Poly.
- **A text notation.** Version 1 is JSON. A readable notation can be added later
  over the same constructs, and should wait until people have written enough JSON
  to show what is tedious.
- **Loudness beyond accents.** A spec says which hits are stressed. How much louder
  they play is the engine's choice, and graded dynamics wait for a later version.
- **Sound.** A spec names lanes, not samples or MIDI notes. Mapping lanes to
  instruments belongs to the engine.
- **Pitch.** Sieves apply to pitch as readily as to rhythm. Nothing should prevent
  that later, and nothing in version 1 provides it.
- **Replacing Poly's saved state.** A spec is not a preset format. Poly's state
  holds settings the language deliberately does not describe.

## Decisions for assessment

1. **Where does this live?** Decided (2026-12-21): its own public repository,
   `groove-spec`, under Apache-2.0. Poly's support for it stays in Poly.
2. **What is the reference evaluator written in?** Decided (2026-12-21): C++17, so
   Poly can link it. The conformance cases are plain JSON, so a Java or JavaScript
   implementation is not second-class.
3. **Does GS1 cover loudness?** Decided (2026-12-21): accents only. An accent is a
   second pattern on the same lane, so it reuses the pattern language whole, and
   the first grooves played are not all at one volume.
4. **What is it called?** "Groove spec" is a working name.
