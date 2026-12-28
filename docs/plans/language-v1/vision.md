---
class: gated
---

# Groove spec — vision

Status: current (2026-12-28)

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
that is the complement one pulse earlier. It was rendered through Poly's engine
over three cycles. The formula has since been checked against [Besada and others (2021)](../../references.md#ref-besada-2021),
and is the case `conformance/psappha.json`.

| Layer | Entered as | Result |
|---|---|---|
| Sieve | fixed pattern | exact |
| Shifted complement | fixed pattern | exact |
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
formulas ([Ariza, 2004](../../references.md#ref-ariza-2004)), probability laws, and probabilistic change between textures
([Gibson, 2023](../../references.md#ref-gibson-2023)). Version 1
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
This includes the first real capability declaration (at most 8 lanes and 64 steps
per cycle today). It does not include the complement defect found above: a spec's
complements are resolved before Poly sees them. Poly fixed the defect separately.

**This lands in Poly's repository with its own ledger.** A milestone lands on one
branch, so a milestone cannot span two repositories.

**Demo:** the GS1 spec plays in a DAW with its accents audible, and a 77-pulse sieve is refused with the
reason.

### GS3 — A spec has a meter and an arrangement

Two layers over the pulses, each optional, so that a spec with neither keeps
the meaning GS1 gives it.

**Meter** groups pulses into beats and beats into bars. It is written as an
ordered list of levels, strongest first, each one a pattern expression: in 4/4 at
16 pulses a bar, the bar, the half bar and the beat. A pulse's metric weight is
the number of levels that contain it, so beat 1 outweighs beat 3, which outweighs
beats 2 and 4. Additive meters such as 2+2+3 are a `cells` level, and hypermeter
is one more level. Short forms such as `4/4` stand for the levels they expand
to. The pulse itself is untouched: meter is laid over it, never built into it.

**Meter is a reference, not a performance.** Declaring a meter accents nothing.
A lane opts in by naming meter levels in its accent; a one-drop that leaves
beat 1 empty, or a line that stresses the weak positions, says so by not doing
that.

**Accent becomes an ordered list of levels**, strongest first: a hit's accent
level is the first pattern in the list that contains it. GS1's single accent
pattern is a list of one. The patterns can be written by hand or taken from the
meter, so major and minor accents on beats 1 and 3 need no new operator. An
engine declares how many levels it can render.

**An arrangement orders passages.** A *passage* is a named definition: the
pattern each lane plays in it, and optionally its own meter. The arrangement is
an ordered list of entries, each naming a passage and its length, so A, B, A
uses A's definition twice. In each passage pulses count from its own start, so
a passage begins on its own downbeat. Every start is computed from the lengths
before it, so position still determines output and playback can start anywhere.
A lane a passage does not play is silent in it. Lanes are named once, by the
ensemble.

**These arrive under a higher `schemaVersion`.** A version 1 reader meeting
them reports the version as unsupported, which is what the version 1 rules
promise.

**This lands here first.** The language, its schema, both evaluators and the
conformance cases change in this repository. Poly's support follows in Poly's
own ledger, as GS2's did.

**Demo:** a 4/4 spec whose hats take major accents on beat 1 and minor accents
on beat 3 from the meter, played through an arrangement of A for 8 bars, B for
12 and A for 4, whose passages start at pulses 0, 128 and 320. A second spec
has a passage in 7/8, counted 2+2+3, whose accents fall on the start of each
group.

To settle when it is planned: whether a length can be given in pulses where no
meter is in force; how an entry or the whole arrangement repeats; whether
pattern names can be local to a passage; whether the pulse may change between
passages; and whether the reserved `section` statement is redefined to name a
passage or dropped.

### GS4 — Lanes relate, and grooves change

The structure and temporal layers of the design: one lane answering or avoiding
another, and processes such as construction and phase shift. Their spans are
counted in bars and passages, which GS3 defines.

### GS5 — A spec can say what it is aiming for

Measurements get definitions, then the goal clauses that use them. The search for
grooves satisfying a spec belongs to an engine, not to the language. The
syncopation measures are defined against GS3's metric weights.

### GS6 — A spec can state a law

Probability laws as an event source, and probabilistic transitions between
passages: a law that draws the arrangement from the seed before playback. This is
where Xenakis's stochastic and Markov work becomes expressible.

## Sequencing

GS1 blocks everything. GS2 depends only on GS1, and should follow it immediately:
**a language with no engine is untested, and a flaw found after GS3 costs more to
fix than one found after GS1.** GS3 depends on GS2, for the same reason, and on
nothing else. GS4, GS5 and GS6 each depend on GS3, because their spans are
counted in bars, their measurements are weighed against the meter, and their
transitions move between passages. They are independent of each other.

Only GS1, GS2 and GS3 are sized to plan now. The rest are here so that the
earlier milestones can be checked against them.

## Out of scope

- **Turning prose into specs.** The July compiler design stays archived in Poly.
- **A text notation.** Version 1 is JSON. A readable notation can be added later
  over the same constructs, and should wait until people have written enough JSON
  to show what is tedious.
- **Loudness beyond accents.** A spec says which hits are stressed and, from GS3,
  which of them more strongly than others. How much louder they play is the
  engine's choice, and dynamics beyond accent levels wait for a later version.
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
5. **Does a meter accent anything by itself?** Decided (2026-12-22): no. Meter
   says where the strong beats are; a lane opts in to accents from it.
6. **How are accents graded?** Decided (2026-12-22): an ordered list of
   patterns, strongest first, a hit taking the level of the first that contains
   it. Major and minor accents are the first two levels.
7. **Where does a passage's pulse count start?** Decided (2026-12-22): at the
   passage's own start, so each passage begins on its downbeat.
8. **When are meter and arrangement built?** Decided (2026-12-22): after Poly
   performs version 1, and before lanes relate, since every later milestone
   counts in bars or passages. Narrowed (2026-12-23): after the first milestone of
   Poly's groove-spec ledger, not all of GS2.
9. **What is a unit of an arrangement called?** Decided (2026-12-22): a
   *passage*. "Section" is reserved for goal clauses, "part" means an
   instrument to musicians, "phrase" and "scene" are Poly's, and "period" is a
   pattern's.
