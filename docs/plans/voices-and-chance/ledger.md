---
class: gated
---

# Voices, chance and pitch — delivery ledger

Status: current (2026-12-30)

**Source:** docs/plans/voices-and-chance/vision.md

Assessed on 2026-12-25 at `917df05`. The vision is the input, `docs/language-design.md` defines the language, and this
file is the plan of record. Milestones continue the numbers of the other two ledgers, and rows are `VC`.

## Reconciliation

**Already satisfied:** patterns are sets of integers and are not tied to time (§3.1), so a sieve of pitches needs no
new operator. A passage can already use another sieve than the one before it.

**Partly satisfied:**

- Version numbers already keep an earlier spec's meaning, and nothing yet checks that raising a spec's version leaves
  its result alone. The versions 1 and 2 cases that perform were raised to 3 by hand on 2026-12-25, and none changed.
- The two evaluators are compared on every case, and on no random spec.
- The key `law` is reserved, and is reported as unsupported.

**Contradicted by the current state:** the vision's first draft put all its steps in version 4. A version that has been
released cannot gain constructs, since a reader of it would call them malformed. So each milestone has its own version, 4 to 7,
and the vision was corrected. Its first draft also put the guide's chapters in M008 to M010, which would have held each on
the guide's page. They are M012, in `docs/plans/guide/ledger.md`.

Everything else is outstanding.

**Added on 2026-12-30: M016,** by decision of the owner after reading the *Achorripsis* study, and not from the vision.
Assessed at `a1997df`. Of what was asked:

- **Already satisfied:** a passage's meter starts again at each entry (§3.7), so in the language every section begins on a bar.
- **Partly satisfied:** an entry's length can be given without a lane that plays, by a silent lane whose pulse is a whole section.
  It is then a part of the ensemble that no engine has a sound for, and it counts towards `maxLanes`.
- **Contradicted by the current state:** the example engine writes a time signature only where the meter changes, so the bars of
  its MIDI file run on across a section that ends within one. Its test expects this.
- **Outstanding:** a length that names no lane, and a way to say that many sections are alike.

**The rule for every slice.** The design changes first, then the schema, both evaluators, the cases and the README together.
Every case that performed before the slice performs the same after it.

## Milestone M008 — One drum can have several sounds

**Vision:** A person with a drum machine can say which of a drum's sounds each hit takes, or tune it by a few steps, and
a person who writes only kick, snare and hats sees no change at all.
**Branch:** milestone/M008-several-sounds
**Status:** done
**Demo:** A hat that opens once a bar and toms that go round two sounds, in a MIDI file that plays on a drum machine. With
the two choosing statements taken out, the same spec gives the same hits.

There is no chance in this milestone, so every result can be worked out by hand.

**Why the slices run in this order.** S02 depends on S01, which starts version 4 and has the random comparison
that the new constructs then go through. S03 depends on S02 because a tuned drum is chosen for in the same way as a voice.
S04 depends on both because the example engine plays both.

### Slice M008/S01 — Drum specs are held to their meaning

**Validation:** format, doc-discipline, unit, asan, gcc, fixtures, schema, conformance, random
**Evidence:** evidence/M008-S01.md
**Plan:** M008-S01-plan.md
**Status:** done

**Definition of Done**

- [x] A version 4 document is read, and every case that performs gives the same result with its version raised to 4
- [x] `groovespec needs` gives the declaration it gave before for every case that existed before the slice
- [x] Random valid and refused specs give the same answer in both evaluators, in CI, from a seed that is printed, and a planted difference is seen to fail
- [x] A period beyond one evaluator's own limit is not counted as a difference
- [x] A document may have a title and comments from version 4, and they change nothing that it plays

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| VC01 | Every spec that plays today plays the same (vision, Step 1) | `tests/`, `conformance/` | Token `conformance`, no existing case changed | `done` |
| VC02 | Moving to the new version changes nothing by itself (Step 1) | `tools/`, `src/`, `python/groovespec/`, `schema/` | Token `conformance`, every case that performs raised to 4 | `done` |
| VC03 | A drum spec needs nothing new from an engine (Step 1) | `tests/` | Token `unit`, `needs` compared with recorded output | `done` |
| VC04 | Random specs are compared between the two evaluators in CI (Proposed milestones). Partly there: they are compared on every case | `tools/`, `.github/workflows/ci.yml` | Token `random`, seen failing on a planted difference | `done` |
| VC05 | A document can carry a title and notes (Proposed milestones), written `title` and `comment` | `src/`, `python/groovespec/`, `schema/` | Tokens `schema` and `conformance` over the slice's cases | `done` |

### Slice M008/S02 — A lane names its sounds

**Depends:** M008/S01
**Validation:** format, doc-discipline, unit, asan, gcc, fixtures, schema, conformance, random
**Evidence:** evidence/M008-S02.md
**Plan:** M008-S02-plan.md
**Status:** done

**Definition of Done**

- [x] The design settles, and the owner approves before code: how `cycle` counts hits, what a silent hit does to it, how voices act with processes, and what an unchosen voice is
- [x] A lane can name voices, and each hit takes one by position or in turn
- [x] A lane that uses neither has no new field in its result
- [x] An engine that holds fewer voices than a chosen lane names is told how many it needs
- [x] Voices are shown by `groovespec show`, and `needs` asks for them
- [x] The two evaluators agree on every new case and on random specs with voices, and the README shows a hat that opens

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| VC06 | A lane names its sounds in order (Step 2) | `src/`, `python/groovespec/`, `schema/` | Tokens `schema` and `conformance` | `done` |
| VC07 | `where` chooses by position, the first match winning (Step 2) | `src/`, `python/groovespec/`, `schema/` | Token `conformance` over the slice's cases | `done` |
| VC08 | `cycle` gives the hits the voices in turn (Step 2) | `src/`, `python/groovespec/`, `schema/` | Token `conformance` over the slice's cases, with each process | `done` |
| VC09 | A drum result has nothing new in it (Step 1) | `src/`, `python/groovespec/`, `schema/` | Token `conformance`, no existing expected result changed | `done` |
| VC10 | An engine with too few voices refuses, with the number (Step 2) | `src/`, `python/groovespec/`, `schema/` | Token `conformance` over the capability cases | `done` |
| VC11 | The command and the README show voices | `tools/groovespec/`, `README.md` | Tokens `unit` and `conformance` | `done` |

### Slice M008/S03 — A drum can be tuned

**Depends:** M008/S02
**Validation:** format, doc-discipline, unit, asan, gcc, fixtures, schema, conformance, random
**Evidence:** evidence/M008-S03.md
**Plan:** M008-S03-plan.md
**Status:** done

**Definition of Done**

- [x] A lane can declare steps around its own sound, and each hit takes one as it takes a voice, with 0 where nothing chooses
- [x] A step outside the declared range is refused at its place
- [x] An engine declares which steps and what range it can tune, and refuses the rest by name
- [x] A lane may have both voices and steps, and the README shows a tuned drum with no note or key in it

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| VC12 | A drum is tuned by a limited number of steps (Step 2) | `src/`, `python/groovespec/`, `schema/` | Tokens `schema` and `conformance` over the slice's cases | `done` |
| VC13 | An engine says how far, and how finely, it can tune (Step 2) | `src/`, `python/groovespec/`, `schema/` | Token `conformance` over the capability cases | `done` |

### Slice M008/S04 — A drum machine plays them

**Depends:** M008/S03
**Validation:** format, doc-discipline, unit, asan, gcc, fixtures, schema, conformance, examples
**Evidence:** evidence/M008-S04.md
**Plan:** M008-S04-plan.md
**Status:** done

**Definition of Done**

- [x] `midi-engine` writes each voice as its own note, given by `--note hat.open=46`, or guessed only where General MIDI has that drum
- [x] A voice it cannot guess, and a tuned lane it was not told where to play, are refused with the option to use
- [x] Ahead and live still give the same hits, with their voices and steps, and live still allocates nothing
- [x] The command and library pages say how to write drums alone first, and then how to add voices, and every output on them is generated
- [x] The owner has heard the demo

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| VC14 | The example engine maps voices and steps to MIDI (Step 2) | `examples/midi-engine/` | Token `examples`, the file read back | `done` |
| VC15 | The written pages put drums alone first (The guide) | `docs/command.md`, `docs/library.md`, `README.md` | Token `doc-discipline`; each page read by the owner | `done` |
| VC16 | Poly performs voices, and what follows them. **Accepted here:** it changes Poly, so it belongs in Poly's ledger | Poly | Row in Poly's ledger | `accepted` |

## Milestone M009 — A rhythm can vary, and vary the same way everywhere

**Vision:** A person can say how likely a hit or a sound is, and whether a passage repeats what was drawn or
draws again, and every engine gives the same result from the same seed.
**Branch:** milestone/M009-chance
**Status:** done
**Demo:** A hat pattern with hits left out by chance, its passage played twice: the same both times with
`repeat`, different with `redraw`, and the same in both evaluators each time.

Everything here is version 5.

**Why the slices run in this order.** S02 depends on S01, which defines the generator. S03 depends on S02 because it
says what happens to a draw when it comes round, and there must be a second kind of draw to show that each decides for itself.

### Slice M009/S01 — Hits are kept by chance

**Depends:** M008/S04
**Validation:** format, doc-discipline, unit, asan, gcc, fixtures, schema, conformance, examples, random
**Evidence:** evidence/M009-S01.md
**Plan:** M009-S01-plan.md
**Status:** done

**Definition of Done**

- [x] The design settles, and the owner approves before code: the generator, its key, the order in which laws and processes act, and how a result describes a lane that never repeats
- [x] A law keeps each hit of a lane with a stated chance, and a chance of 0 and of 1 are each a case
- [x] A law can concern only the hits that a pattern or a level of the meter names, and leaves the others as they were
- [x] Both evaluators give the same hits for the same seed, using whole numbers alone, and whether a hit sounds is found without playing what comes before it
- [x] Over many seeds the number of hits kept follows the law, within a stated bound
- [x] A document with a law and no seed is refused, and the command can take another seed
- [x] §1 of the design no longer tests laws over many seeds alone

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| VC17 | A generator that every engine has alike (Step 3) | `docs/language-design.md`, `src/`, `python/groovespec/` | Token `conformance` over stated draws | `done` |
| VC18 | `keep`: a law says how many of a pattern's hits sound (Step 3) | `src/`, `python/groovespec/`, `schema/` | Token `conformance`; a test over many seeds under token `unit` | `done` |
| VC19 | A document has a seed, and the command can take another (Step 3) | `src/`, `python/groovespec/`, `schema/`, `tools/groovespec/` | Tokens `conformance` and `unit` | `done` |
| VC20 | An engine declares the laws it performs | `src/`, `python/groovespec/`, `schema/` | Token `conformance` over the capability cases | `done` |

### Slice M009/S02 — Sounds are drawn by weight

**Depends:** M009/S01
**Validation:** format, doc-discipline, unit, asan, gcc, fixtures, schema, conformance, examples, random
**Evidence:** evidence/M009-S02.md
**Plan:** M009-S02-plan.md
**Status:** done

**Definition of Done**

- [x] A law draws each hit's voice or step by whole-number weights
- [x] Drawing a voice changes no hit, and adding a law to one lane changes no draw of another
- [x] Over many seeds the voices follow their weights, within a stated bound

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| VC21 | Weights over voices and steps (Step 3) | `src/`, `python/groovespec/`, `schema/` | Token `conformance`; a test over many seeds under token `unit` | `done` |

### Slice M009/S03 — Repeat or redraw is always written down

**Depends:** M009/S02
**Validation:** format, doc-discipline, unit, asan, gcc, fixtures, schema, conformance, examples, random
**Evidence:** evidence/M009-S03.md
**Plan:** M009-S03-plan.md
**Status:** done

**Definition of Done**

- [x] Every law in a passage says `repeat` or `redraw`; one that says neither is refused with a sentence that names both
- [x] `repeat` gives the same outcome each time the passage plays, and `redraw` a new one that the seed still fixes
- [x] Two laws of one lane can differ, and each keeps to its own
- [x] Adding an entry of another passage changes no draw, and is a case
- [x] `loop` plays a drawn length of bars round, at the root and in a passage
- [x] `again` at the root is refused
- [x] The README plays one passage twice each way, and a test shows the playings equal in one and different in the other

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| VC22 | A repeated passage says whether it repeats or redraws (Step 3, decided by the owner) | `src/`, `python/groovespec/`, `schema/` | Token `conformance` over the slice's cases | `done` |
| VC23 | A drawn figure can loop (Step 3) | `src/`, `python/groovespec/`, `schema/` | Token `conformance` over the slice's cases | `done` |
| VC24 | The choice is shown to a first reader | `README.md` | The README's examples as cases, under token `conformance` | `done` |

## Milestone M010 — A sieve can be a scale

**Vision:** A person can write a scale as a sieve, let a law or a cycle choose from it, and hear the
harmony turn when the next passage has other moduli.
**Branch:** milestone/M010-pitch
**Status:** done
**Demo:** A lane of notes a quarter tone apart, drawn from a sieve on 8 and 5 and then from one on 11 and 13 with the same
seed, in a MIDI file that sounds at the right pitches.

Everything here is version 6.

**Why the slices run in this order.** S02 depends on S01 because lengths and dynamics are chosen in the way S01 settles for
pitch. S03 depends on S02 because the example engine plays all three.

### Slice M010/S01 — Pitch is chosen from a sieve

**Depends:** M009/S03
**Validation:** format, doc-discipline, unit, asan, gcc, fixtures, schema, conformance, random
**Evidence:** evidence/M010-S01.md
**Plan:** M010-S01-plan.md
**Status:** done

**Definition of Done**

- [x] The design settles, and the owner approves before code: how an origin is written, how a member of a sieve is numbered, and what a sieve with no member in range means
- [x] A law or a cycle chooses from the members of a pattern within the lane's range
- [x] Two ways of writing one sieve give the same notes
- [x] A sieve on 11, 13, 17, 19 and 23 can be chosen from, without listing its period
- [x] A law in a passage can draw as it would in another passage, so one line can be heard in two sieves
- [x] What is said of Xenakis's practice has been checked against a published source, or is not a case

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| VC25 | A lane's pitch has an origin and a range (Step 4) | `src/`, `python/groovespec/`, `schema/` | Tokens `schema` and `conformance` | `done` |
| VC26 | A pitch is chosen from a sieve, by a law or in turn (Step 4) | `src/`, `python/groovespec/`, `schema/` | Token `conformance` over the slice's cases | `done` |
| VC27 | Moduli change from one passage to the next (Step 4). Partly there: patterns do already | `conformance/`, `README.md` | The milestone's demo as a case, under token `conformance` | `done` |
| VC39 | `like`: a law draws as if it stood in another passage (added by the owner, 2026-12-27) | `src/`, `python/groovespec/`, `schema/` | Token `conformance` over the slice's cases | `done` |
| VC28 | Whether a number is in a sieve is found without its period (Step 4) | `src/`, `include/groovespec/` | Token `unit` over sieves beyond the limit | `done` |

### Slice M010/S02 — Notes have length and loudness

**Depends:** M010/S01
**Validation:** format, doc-discipline, unit, asan, gcc, fixtures, schema, conformance, random
**Evidence:** evidence/M010-S02.md
**Plan:** M010-S02-plan.md
**Status:** done

**Definition of Done**

- [x] A lane can give its notes lengths, and one that does not is unchanged
- [x] A lane can declare a range of loudness and choose from it, and the design says how that stands beside accents
- [x] An engine declares both, and refuses what it lacks

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| VC29 | Notes have a length (Step 4) | `src/`, `python/groovespec/`, `schema/` | Token `conformance` over the slice's cases | `done` |
| VC30 | Dynamics are chosen from a declared range (Step 4) | `src/`, `python/groovespec/`, `schema/` | Token `conformance` over the slice's cases | `done` |

### Slice M010/S03 — The example engine plays pitches

**Depends:** M010/S02
**Validation:** format, doc-discipline, unit, asan, gcc, fixtures, schema, conformance, examples
**Evidence:** evidence/M010-S03.md
**Plan:** M010-S03-plan.md
**Status:** done

**Definition of Done**

- [x] Pitches, lengths and dynamics are written to MIDI, and one finer than a semitone sounds at its pitch
- [x] What the engine cannot write is refused
- [x] A hit in the JavaScript module says its voice, step, length and dynamic, drawn or not
- [x] The owner has heard the demo

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| VC31 | Melodic MIDI (Proposed milestones) | `examples/midi-engine/` | Token `examples`, the file read back | `done` |
| VC40 | The JavaScript module says what each hit takes (added by the owner, 2026-12-27) | `web/` | Token `wasm`, its hits compared with `hitAt` | `done` |

## Milestone M011 — A field can change as it plays

**Vision:** A person can make a scale or a density move while a passage plays, and lay out a whole piece as a grid of
densities.
**Branch:** milestone/M011-moving-fields
**Status:** done
**Demo:** A grid of lanes and sections, each cell with its own density, over a sieve whose moduli change on the way.

Everything here is version 7.

**Why the slices run in this order.** Neither needs the other, and S02 depends on S01 only so that one slice at a time
changes the same files.

### Slice M011/S01 — Moduli change within a passage

**Depends:** M010/S03
**Validation:** format, doc-discipline, unit, asan, gcc, fixtures, schema, conformance, random
**Evidence:** evidence/M011-S01.md
**Plan:** M011-S01-plan.md
**Status:** done

**Definition of Done**

- [x] The design settles, and the owner approves before code: how new moduli are given, and what becomes of a remainder the new modulus has no room for: dropped, wrapped or refused, as the document says
- [x] A change of moduli keeps the formula, and never replaces it with its members
- [x] The language design's open question on changing moduli is answered, with examples from published sources

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| VC32 | An operator for changing moduli (Step 4) | `src/`, `python/groovespec/`, `schema/` | Token `conformance` over the slice's cases | `done` |

### Slice M011/S02 — Density moves, and is laid out as a grid

**Depends:** M011/S01
**Validation:** format, doc-discipline, unit, asan, gcc, fixtures, schema, conformance, examples, random
**Evidence:** evidence/M011-S02.md
**Plan:** M011-S02-plan.md
**Status:** done

**Definition of Done**

- [x] The chance of a hit can move from one value to another over a span of bars
- [x] A piece can be written as densities by lane and section, and each cell is a law that can be read back
- [x] The owner has heard a piece made this way

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| VC33 | Density over a span (Proposed milestones) | `src/`, `python/groovespec/`, `schema/` | Token `conformance` over the slice's cases | `done` |
| VC34 | A grid of densities by lane and section (Proposed milestones) | `src/`, `python/groovespec/`, `schema/` | Token `conformance` over the slice's cases | `done` |
| VC35 | Random walks and Markov movement between passages. **Accepted:** both need memory of what came before | — | Reserved name `transition` | `accepted` |
| VC36 | Glissandi, and several hits of a lane on one pulse. **Accepted:** out of scope | — | Vision, Out of scope | `accepted` |
| VC37 | Sounds themselves. **Accepted:** an engine maps voices and pitches | — | Vision, Out of scope | `accepted` |
| VC38 | The guide's paths, and the tests that keep drums to drums. **Accepted here:** they are GG44 to GG49 of the guide's ledger | `docs/plans/guide/ledger.md` | Rows in that ledger | `accepted` |

## Milestone M016 — A section is plain to read, and to find

**Vision:** A person can lay out a piece in sections of any length without borrowing an instrument to measure them, and
find the start of each section in a DAW.
**Branch:** milestone/M016-sections
**Status:** in-progress
**Demo:** *Achorripsis* says that it has 28 sections of 13/2 whole notes in one line that names no instrument. Its MIDI file
opens in a DAW with a marker and a bar line at each section, and has the notes it had before.

S01 changes the example engine and not the language. S02 is version 8:

```json
"arrangement": [{"passage": "field", "length": "13/2", "times": 28}]
```

**Why the slices run in this order.** S02 rewrites the study and makes its MIDI file again, which needs the bar lines and
markers of S01. The language does not need them.

**Changed on 2026-12-30, before any code:** the owner asked for the rest in S01, so two lines of its definition of done were rewritten, and one was added for *Akea*, which writes its rest in the spec. VC43 takes in the 20 other MIDI files that the engine made, and VC48 lets a drum chapter use version 8 where it names no voice, chance or pitch.

### Slice M016/S01 — The bars of a MIDI file follow the arrangement

**Validation:** format, doc-discipline, conformance, examples
**Plan:** M016-S01-plan.md
**Evidence:** evidence/M016-S01.md
**Status:** done

**Definition of Done**

- [x] Where an entry ends within a bar, the file has a time signature for the short bar, and the meter's own again where the next entry starts
- [x] In *Achorripsis* each of the 28 sections is six bars of 4/4 and one of 2/4, and starts on a bar
- [x] The file has a marker at the start of every entry, which names its passage and says which playing of it this is
- [x] Where MIDI has no time signature for a short bar, the bar is the shortest that MIDI can write and that holds it, a rest fills the difference, and the engine says so and names the entry
- [x] `17-akea-scale-and-rest.json`, whose second section left 2/3 of a whole note, ends that section with a rest of its own and a bar of 3/4. It has the 203 notes it had before
- [x] A piece whose entries are all whole bars has the time signatures it had before
- [x] No note of any case or example changes its length, pitch or velocity, and none changes its time but those after such a rest, which are later by exactly its length
- [x] The owner has opened the study's file in Cubase and found its sections by bar and by marker

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| VC41 | A section that ends within a bar pushes every later bar line off the music. Five studies have one: 02, 07, 16, 17 and 26 | `examples/midi-engine/` | Token `examples`, its test of signatures changed first and seen failing | `done` |
| VC42 | Sections cannot be found by name in the MIDI file | `examples/midi-engine/` | Token `examples`, markers compared with the arrangement | `done` |
| VC43 | Every MIDI file in the repository is made again, the 16 studies and the 20 ancient Greek and Byzantine pieces | `examples/` | Token `examples`, which does not read these files today and is widened to compare each file with its spec; the owner's approval, recorded in `M016-decisions.md` | `done` |
| VC44 | A tempo or another meter that makes a section whole bars. **Accepted:** 13/8 gives the same notes and changes what the source calls a bar, 8 bars at 128 leaves 93 % of notes off the thirty-seconds, and a spec sets no tempo (§10) | — | Put to the owner on 2026-12-30 | `accepted` |

### Slice M016/S02 — A section has a length of its own

**Depends:** M016/S01
**Validation:** format, doc-discipline, unit, asan, gcc, wasm, fixtures, schema, conformance, examples, guide, random, references
**Plan:** M016-S02-plan.md
**Evidence:** evidence/M016-S02.md
**Status:** in-progress

**Definition of Done**

- [ ] The design settles, and the owner approves before code: how a length is written and which are refused, what `maxEntries` counts, what becomes of a `times` too large to lay out, and where a problem in a repeated entry is reported
- [ ] A version 8 entry gives its length as exactly one of `bars`, `pulses` with `of`, or `length` in whole notes
- [ ] An entry with `times` performs exactly as that many entries written out: the same starts, playings, draws and cells of a grid
- [ ] A grid has a cell for each section, so a row beside `"times": 28` has 28
- [ ] Every document of an earlier version performs as before, and with its version raised to 8
- [ ] *Achorripsis* names no lane in its arrangement, and has the 3,788 notes it had before
- [ ] The README and the guide give `length` for a section, and keep `of` for a length that is a lane's own, such as one walk up a scale

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| VC45 | A section's length can be given without naming a lane | `docs/language-design.md`, `src/`, `python/groovespec/`, `schema/`, `tools/groovespec/` | Token `conformance` over the slice's cases | `open` |
| VC46 | Sections that are alike are written once, with `times`. It reopens M002's choice of no repeat count, which was made before there was a grid | `docs/language-design.md`, `src/`, `python/groovespec/`, `schema/`, `tools/groovespec/` | Token `conformance`, each case paired with its entries written out; token `random` | `open` |
| VC47 | In *Achorripsis* the flute measures the sections, though it has nothing to do with them | `examples/xenakis-studies/` | Token `examples`, its file's notes compared with those of S01 | `open` |
| VC48 | The README and guide teach the plain form first | `README.md`, `docs/guide/` | Tokens `guide` and `doc-discipline` | `open` |
| VC49 | A rule that `of` names a lane that does not play. **Accepted:** it would refuse twelve ancient Greek and Byzantine examples whose one lane is the voice, and `length` removes the need | — | Put to the owner on 2026-12-30 | `accepted` |
| VC50 | A grid that holds its own sections, in place of an arrangement. **Accepted:** a piece's form would have two ways to be written, and an introduction or a coda would have no place | — | Put to the owner on 2026-12-30 | `accepted` |
