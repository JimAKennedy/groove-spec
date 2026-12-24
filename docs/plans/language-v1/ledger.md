---
class: gated
---

# Groove spec, version 1 — delivery ledger

Status: current (2026-12-24)

**Source:** docs/plans/language-v1/vision.md

Assessed on 2026-12-21, and again on 2026-12-23 for the vision's meter and
arrangement milestone. M003 was added on 2026-12-24, by decision of the user after
M002's review, and not from the vision. Assessed again on 2026-12-24 for the vision's
GS4, which gave M004. The vision is the input and `docs/language-design.md`
defines the language; this file is the plan of record. Section numbers in the
rows refer to the language design.

## Reconciliation

The repository holds documents and no code, so nothing asked for is already
satisfied. The design settles what each construct means, and nothing yet proves
that it can be built as written. The vision's
decisions on repository, evaluator language and accents are taken; the name is
still a working one.

The vision proposes six milestones. **The first and third are in this ledger,**
as M001 and M002, and half of the fourth is M004. The second changes Poly and gets its
own ledger there. The rest are recorded as accepted rows in M001's last slice, because the ledger
format has no milestone-level row.

**Reconciled for M002 on 2026-12-23.** Of the vision's GS3 items, one was already
satisfied: a version 1 reader reports a higher `schemaVersion` as unsupported
(§4.2). One was partly satisfied: accents exist, as a single pattern (§3.5), and an
engine declares them only as supported or not (§4.1). One was contradicted by the
current state: the vision counts a meter in *the* pulses, but a pulse belongs to
each lane and may differ between lanes (§4). Decided: a meter has a pulse of its
own, and a hit is weighed by its time in whole notes. The rest is outstanding.

**Reconciled for M004 on 2026-12-24.** Of the vision's six milestones, GS1 and GS3 are
satisfied, by M001 to M003. GS2 is partly satisfied: Poly performs version 1, and
performing version 2 is Poly's (GS45). GS4, GS5 and GS6 are outstanding: their names are
reserved and reported as unsupported, and nothing performs them. One claim is
contradicted: the vision says GS4, GS5 and GS6 are independent, but the design defines
every lane relationship by a measurement (§3.2), in a `docs/descriptor-spec.md` that does
not exist. So GS4 is split. Its processes need no measurement and are M004; its
relationships wait for GS5's definitions (GS18). The design is out of date in one place:
§3.4 counts a process's bars from the start of the spec, and was written before passages.

The order proposed after M004 is measurements, then relationships and goals, then laws.
None is planned until M004 has shipped.

## Milestone M001 — A rhythm has a written form with one meaning

**Vision:** A person can write a rhythm as a short document that states its
structure, and anyone can compute exactly which pulses it hits and which of those
are accented, without reading Poly.
**Branch:** milestone/M001-pattern-language
**Status:** done
**Demo:** The *Psappha* document evaluates to its published onsets, with its second
layer written as a complement of the first, in two implementations that share no
code.

**Why the slices run in this order.** S02 depends on S01 because reading a document
produces the pattern values S01 defines. S03 depends on S02 because a conformance
case is a whole document plus its expected result, including refusals.

### Slice M001/S01 — Patterns become hits

**Validation:** format, doc-discipline, unit, asan, fixtures
**Evidence:** evidence/M001-S01.md
**Plan:** M001-S01-plan.md
**Status:** done

**Definition of Done**

- [x] Every version 1 pattern operator in the language design evaluates to a
      period and a list of onsets
- [x] `euclid` equals Bjorklund's algorithm, rotation included, for every pair up
      to 64 steps
- [x] Sieves equal `music21` on at least 500 generated expressions that use union,
      intersection and complement
- [x] Every algebraic law in the language design is a named test over generated
      patterns
- [x] Given a hit pattern and an accent pattern, the result says which hits are
      accented, and an accent on a rest adds nothing
- [x] Invalid arguments, unknown names, circular names and over-long periods each
      return a distinct error, with no exception and no crash
- [x] The library builds and passes on Linux, macOS and Windows in CI

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GS01 | A C++17 library that Poly can link, with build, tests and CI | `CMakeLists.txt`, `.github/workflows/ci.yml` | CI job `build-and-test` on three platforms; test `Consumer.LinksFromSubdirectory` | `done` |
| GS02 | Pattern operators evaluate to onsets (§3.1) | `src/evaluate.cpp` | Test suite `Evaluate`, one case per operator; fixture `sieves.json` | `done` |
| GS03 | `euclid` fixes the rotation, not only the spacing (§3.1) | `src/evaluate.cpp` | Test `Euclid.MatchesTableTo64` against fixture `euclid.json` | `done` |
| GS04 | Specs that differ only in how they are written are the same rhythm (§3.1, Equality and Laws) | `src/onsets.cpp` | Test suite `Laws`; test `Equality.IgnoresWrittenPeriod` | `done` |
| GS05 | Accents mark hits and never add them (§3.5) | `src/evaluate.cpp` | Tests `Accent.OnRestAddsNothing` and `Accent.PeriodMayDiffer` | `done` |
| GS06 | Patterns can be named and referred to; cycles are refused (§3.1) | `src/evaluate.cpp` | Tests `Ref.Resolves`, `Ref.Unknown` and `Ref.Cycle` | `done` |
| GS07 | The formula is the pattern; onsets are computed from it (§2, principle 9) | `include/groovespec/pattern.h` | Test `Pattern.SurvivesEvaluation` | `done` |
| GS08 | The language has no period limit; an evaluator declares its own and names it when it refuses (§3.1) | `include/groovespec/evaluate.h` | Test `Limit.NamesPeriodAndLimit` | `done` |

### Slice M001/S02 — A document is read or refused

**Depends:** M001/S01
**Validation:** format, doc-discipline, unit, asan, schema
**Evidence:** evidence/M001-S02.md
**Plan:** M001-S02-plan.md
**Status:** done

**Definition of Done**

- [x] A JSON schema exists, and every version 1 example in the language design
      validates against it
- [x] Reading a valid document yields its lanes, pulses, named patterns and `play`
      statements, accents included
- [x] A malformed document is refused with the location of the fault and the reason
- [x] Every construct the design reserves is reported as unsupported by name, and
      never as malformed or by silence
- [x] A document checked against an engine's declared capabilities yields every
      missing capability, each naming its statement

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GS09 | A schema for version 1 documents (§4) | `schema/groove-spec.schema.json` | Token `schema` over every example and case | `done` |
| GS10 | Malformed documents are refused with a location and reason | `src/read.cpp` | Test suite `Malformed`, one case per rule, including two `play` statements for one lane and nesting beyond four levels | `done` |
| GS11 | Space is reserved for laws, transitions and the later strata (§1, §3.4, §4) | `src/read.cpp` | Test `Reserved.EachIsUnsupportedByName`, driven by the design's reserved list | `done` |
| GS12 | Lanes declare a pulse, which may differ between lanes (§4) | `src/read.cpp` | Test `Pulse.PerLane` | `done` |
| GS13 | Engines declare limits, and a refusal says which part and why (§4.1) | `src/capabilities.cpp` | Test `Capabilities.RefusesSeventySevenPulses` against a 64-step declaration | `done` |

### Slice M001/S03 — Anyone can check an implementation

**Depends:** M001/S02
**Validation:** format, doc-discipline, unit, asan, schema, conformance
**Evidence:** evidence/M001-S03.md
**Plan:** M001-S03-plan.md
**Status:** done

**Definition of Done**

- [x] Conformance cases are JSON files that need no C++ to use, each pairing a
      document with its expected hits and accents or its expected refusal
- [x] The C++ library passes every case
- [x] A second evaluator that contains no C++ and shares no code with the first
      passes every case
- [x] *Psappha*'s opening is a case, and the published source its formula was
      checked against is named in the case
- [x] The README takes a reader from an empty file to a working spec with accents

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GS14 | Conformance cases any implementation can run | `conformance/` | Token `conformance`; test `Conformance.AllCases` | `done` |
| GS15 | *Psappha* is written as its formula, with its other layers as relationships to the first | `conformance/psappha.json` | Case `psappha`, whose `source` field names the publication | `done` |
| GS16 | A person writing by hand is the first reader | `README.md` | The README's example is case `readme`, extracted by the `conformance` token | `done` |
| GS17 | Poly performs a spec. Complements of fixed patterns need no fix in Poly for this, because this library resolves them before Poly sees them; the defect in Poly's own interlock setting was Poly's to fix, and its M001 fixed it. **Accepted here:** it changes Poly, and a milestone lands on one branch, so it gets a ledger in Poly's repository | Poly | Row in Poly's ledger | `accepted` |
| GS18 | Lanes relate: `role` and `relation` (vision GS4, first half; its second half, grooves that change, is M004). **Accepted:** the design defines each relationship by measurements that do not exist yet, so it follows them (GS19) | — | Reserved names, GS11 | `accepted` |
| GS19 | A spec states what it is aiming for (vision GS5). **Accepted:** needs measurement definitions that do not exist, and M002's metric weights | — | Reserved names, GS11 | `accepted` |
| GS20 | A spec states a probability law, or a probabilistic transition between passages (vision GS6). **Accepted:** later milestone, after M002 | — | Reserved names, GS11 | `accepted` |
| GS21 | Turning prose into specs. **Accepted:** out of scope | — | Vision, Out of scope | `accepted` |
| GS22 | A readable text notation. **Accepted:** waits until people have written enough JSON to show what is tedious | — | Vision, Out of scope | `accepted` |
| GS23 | Graded dynamics. **Accepted:** version 1 has accents only; M002 adds accent levels, and dynamics beyond them wait | — | Language design §10, question 5 | `accepted` |
| GS24 | Mapping lanes to sounds. **Accepted:** belongs to the engine | — | Vision, Out of scope | `accepted` |
| GS25 | Pitch. **Accepted:** not provided, and not prevented | — | Vision, Out of scope | `accepted` |
| GS26 | Replacing Poly's saved state. **Accepted:** a spec is not a preset format | — | Vision, Out of scope | `accepted` |
| GS27 | A final name. **Accepted:** "Groove spec" stands until someone proposes better | — | Vision, decision 4 | `accepted` |

## Milestone M002 — A spec has a meter and an arrangement

**Vision:** A person can say where a groove's strong beats are, which hits stress
them and how strongly, and lay the groove out as passages of given lengths; anyone
can compute exactly when every hit falls and at what accent level, without reading
Poly.
**Branch:** milestone/M002-accents-meter-arrangement
**Status:** done
**Demo:** A 4/4 spec whose hats take major accents on beat 1 and minor accents on
beat 3 from the meter, played through an arrangement of A for 8 bars, B for 12 and
A for 4, whose passages start at pulses 0, 128 and 320; and a passage in 7/8
counted 2+2+3. Both evaluators give the same result.

M002 depends on M001, which is done, and on M001 of Poly's groove-spec ledger, the
first milestone of the vision's GS2 (row GS17), which is done too: Poly renders every
version 1 case that uses a pulse it has, and it merged on 2026-12-23. The rest of GS2
does not hold M002. A flaw in version 1 costs less to fix before meter and
arrangement are built on it. `Depends` can name only slices in this ledger, so
`jk-standards ledger` does not check this; whoever starts M002 must.

Everything M002 adds arrives as `schemaVersion` 2; a document without it keeps
M001's meaning. Each slice changes the design
document first, as an approved design, then the schema, both evaluators, the
conformance cases and the README together, so the two implementations agree at
every slice.

**Why the slices run in this order.** S02 depends on S01 because a meter level
reaches a hit only through the list of accent levels, and because S01 introduces
version 2. S03 depends on S02 because a passage's length is given in bars, which a
meter defines, and a passage may carry its own meter.

### Slice M002/S01 — Accents have levels

**Validation:** format, doc-discipline, unit, asan, fixtures, schema, conformance
**Evidence:** evidence/M002-S01.md
**Plan:** M002-S01-plan.md
**Status:** done

**Definition of Done**

- [x] A version 2 document can give `accent` as an ordered list of patterns, and
      each hit takes the level of the first pattern that contains it
- [x] A single accent pattern means the same as a list holding only it, in both
      versions
- [x] Every version 1 conformance case still passes unchanged, read by a version 2
      reader
- [x] An engine declares how many accent levels it renders, and a document needing
      more is refused with the level count it needs and the engine's limit
- [x] A performance gives each hit's accent level, with no level meaning unaccented
- [x] The two evaluators agree on every new case, including refusals
- [x] The README shows major and minor accents written by hand

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GS28 | Accent is an ordered list of patterns, strongest first; a single pattern is a list of one (§3.5) | `src/evaluate.cpp`, `python/groovespec/patterns.py` | Token `conformance` over the slice's accent-level cases | `done` |
| GS29 | Version 2 documents are read, and version 1 documents keep their meaning (§4, §4.2) | `src/read.cpp`, `python/groovespec/reading.py`, `schema/groove-spec.schema.json` | Tokens `conformance` and `schema` over every M001 case and the slice's version 2 cases | `done` |
| GS30 | An engine declares the accent levels it renders; a refusal names the levels needed and the limit (§4.1) | `src/capabilities.cpp`, `python/groovespec/capabilities.py`, `schema/capabilities.schema.json` | Token `conformance` over the slice's capability cases | `done` |
| GS31 | A performance gives each hit's accent level (§4.3) | `src/perform.cpp`, `python/groovespec/perform.py` | Token `conformance`; the C++ perform tests under token `unit` | `done` |
| GS32 | Major and minor accents written by hand are shown to a first reader | `README.md` | The README's new example is a case, extracted by the `conformance` token | `done` |
| GS33 | A version 1 reader refuses a version 2 document as unsupported. **Accepted:** already satisfied by M001 | — | Case `newer-version` | `accepted` |

### Slice M002/S02 — A spec has a meter

**Depends:** M002/S01
**Validation:** format, doc-discipline, unit, asan, fixtures, schema, conformance
**Evidence:** evidence/M002-S02.md
**Plan:** M002-S02-plan.md
**Status:** done

**Definition of Done**

- [x] A meter declares its own pulse and an ordered list of levels, each a pattern
      expression in that pulse
- [x] Each short form (`4/4`, `3/4`, `6/8` and an additive grouping such as
      `[2, 2, 3]`) expands to the levels the design gives it, each checked by a case
- [x] A pulse's metric weight is the number of levels that contain it, and in 4/4
      beat 1 outweighs beat 3, which outweighs beats 2 and 4
- [x] Declaring a meter changes no hit's accent: a case with a meter and no accent
      opt-in performs exactly as the same case without the meter
- [x] A lane's accent can name meter levels, and a lane whose pulse differs from
      the meter's is weighed by each hit's time in whole notes
- [x] A hit between the meter's pulses has the lowest weight
- [x] The 7/8 passage counted 2+2+3 is a case, with its accents on the start of
      each group
- [x] The two evaluators agree on every new case

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GS34 | A meter has its own pulse and an ordered list of levels, each a pattern expression | `docs/language-design.md`, `src/read.cpp`, `python/groovespec/reading.py`, `schema/groove-spec.schema.json` | Tokens `schema` and `conformance` over the slice's meter cases | `done` |
| GS35 | Short forms `4/4`, `3/4`, `6/8` and additive groupings expand to levels | `src/read.cpp`, `python/groovespec/reading.py` | One conformance case per short form, token `conformance` | `done` |
| GS36 | A pulse's metric weight is the number of levels containing it, and a meter by itself accents nothing | `src/evaluate.cpp`, `python/groovespec/patterns.py` | Token `conformance`, including a case with a meter and no opt-in | `done` |
| GS37 | A lane's accent can name meter levels; hits are weighed by their time in whole notes, and one between the meter's pulses has the lowest weight | `src/evaluate.cpp`, `python/groovespec/patterns.py` | Token `conformance`, including a lane whose pulse differs from the meter's | `done` |
| GS38 | An additive meter: the 7/8 grouping 2+2+3, and a README section on meter | `conformance/`, `README.md` | Its case, and the README's meter example as a case, under token `conformance` | `done` |

### Slice M002/S03 — A groove is an arrangement of passages

**Depends:** M002/S02
**Validation:** format, doc-discipline, unit, asan, fixtures, schema, conformance
**Evidence:** evidence/M002-S03.md
**Plan:** M002-S03-plan.md
**Status:** done

**Definition of Done**

- [x] The design settles the vision's five open questions (lengths in pulses,
      repeats, local pattern names, a different pulse per passage, and the
      reserved `section` statement), and the user approves it before code
- [x] An arrangement names passages in order with lengths, and a passage named
      twice plays its one definition twice
- [x] Each passage counts pulses from its own start, so its first pulse is its own
      pulse 0
- [x] A lane a passage does not play has no hits in it
- [x] A passage whose length is not a whole number of some playing lane's pulses is
      refused, naming the passage and the lane
- [x] A performance with an arrangement is finite, and gives each passage's start
      and each hit's time and accent level
- [x] A document with no arrangement performs as M001 defines it
- [x] An engine declares whether it performs arrangements, and one that does not is
      told so by name
- [x] The A 8 / B 12 / A 4 arrangement is a case, with passages starting at pulses
      0, 128 and 320
- [x] The two evaluators agree on every new case, and the README takes a reader
      from one passage to an arrangement

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GS39 | The vision's five open questions on passages are settled before code | `docs/language-design.md` | The slice's approved design | `done` |
| GS40 | Passages are named definitions, and an arrangement orders them with lengths, reusing a definition | `src/read.cpp`, `python/groovespec/reading.py`, `schema/groove-spec.schema.json` | Tokens `schema` and `conformance` over the slice's arrangement cases | `done` |
| GS41 | Each passage counts pulses from its own start, and a lane it does not play is silent | `src/perform.cpp`, `python/groovespec/perform.py` | Token `conformance` | `done` |
| GS42 | A passage length that is not a whole number of a playing lane's pulses is refused, naming both | `src/evaluate.cpp`, `python/groovespec/patterns.py` | Token `conformance` over the slice's refusal cases | `done` |
| GS43 | A performance with an arrangement is finite and gives passage starts; without one it is M001's | `src/perform.cpp`, `python/groovespec/perform.py`, `include/groovespec/perform.h` | Token `conformance`; every M001 case unchanged | `done` |
| GS44 | The vision's demo arrangement, and a README section from one passage to an arrangement | `conformance/`, `README.md` | Its case, and the README's arrangement example as a case, under token `conformance` | `done` |
| GS46 | An engine declares whether it performs arrangements, and a refusal says which passage it concerns (§4.1) | `src/capabilities.cpp`, `python/groovespec/capabilities.py`, `schema/capabilities.schema.json` | Token `conformance` over the slice's capability cases | `done` |
| GS45 | Poly performs meter, accent levels and arrangements. **Accepted here:** it changes Poly, so it belongs in Poly's ledger | Poly | Row in Poly's ledger | `accepted` |

## Milestone M003 — A name has a greatest length

**Vision:** A short document cannot make a reader use a great deal of memory through
the length of its names, and the length allowed is a rule of the language that a
person can look up.
**Branch:** milestone/M003-name-limit
**Status:** done
**Demo:** A document whose pattern name has 128 characters is read; the same document
with one more character is refused as malformed, with the location of the name. Both
evaluators agree.

`read` reports each reserved construct with a pointer that holds the name it is under,
and before this milestone no rule limited the length of a name. M002's report gives a document of 220 KB that
peaked at 1,269 MB. Decided on 2026-12-24: a name has at most 128 characters. This is
a rule of the language, not an engine's limit, so it belongs in the schema. It refuses
documents that `v2.0.0` reads, and is to be released as `v2.1.0`.

### Slice M003/S01 — Names have at most 128 characters

**Depends:** M002/S03
**Validation:** format, doc-discipline, unit, asan, fixtures, schema, conformance
**Evidence:** evidence/M003-S01.md
**Plan:** M003-S01-plan.md
**Status:** done

**Definition of Done**

- [x] The design states the limit, the names it covers (lane, pattern, passage and
      meter level) and the `schemaVersion`s it applies to
- [x] A name of 128 characters is read and one of 129 is refused as malformed, for
      each kind of name, where it is declared and where it is referred to
- [x] The schema and both evaluators agree on every new case
- [x] Every existing conformance case passes unchanged
- [x] The document from M002's report is refused, and its peak memory, before and
      after, is in the evidence, with that of the same document using a name of 128
      characters

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GS47 | A name has at most 128 characters, and a longer one is malformed (§4) | `docs/language-design.md`, `schema/groove-spec.schema.json`, `src/expression.cpp`, `python/groovespec/reading.py` | Tokens `schema` and `conformance` over the slice's cases, at 128 and 129 characters | `done` |
| GS48 | A small document cannot use a great deal of memory through long names | `src/read.cpp` | A test under token `unit` that the report's document is refused with one problem; peak memory in the evidence | `done` |

## Milestone M004 — A groove can change over time

**Vision:** A person can write that lanes break off every so many bars, that a pattern
builds up or thins out, and that one lane slides against another; anyone can compute
exactly which pulses are hit at every moment, without reading Poly.
**Branch:** milestone/M004-grooves-change
**Status:** in-progress
**Demo:** A 4/4 spec whose toms build up to their pattern over 8 bars, whose cymbals
break for the last bar of every 8, and whose second cymbal then moves one pulse against
the first. Both evaluators give the same hits at every pulse.

**groove-spec and Poly are developed alongside one another.** So some of what M004 delivers
may not work in Poly yet. On 2026-12-24 Poly reads version 2 documents but performs one
accent level and no arrangements (GS45), and it performs no processes (GS63); it refuses a
spec that needs them, with the reason. Until it performs them, only this repository's two
evaluators have tested M004, and what Poly's work shows may still change it, as it did in S04.

Everything M004 adds arrives as `schemaVersion` 3; a document without it keeps its
meaning. Each slice changes the design first, as an approved design, then the schema,
both evaluators, the conformance cases and the README together.

A process is computed, never searched for or drawn at random, so position still
determines output and playback can start anywhere.

**Why the slices run in this order.** S02 depends on S01 because S01 introduces version
3 and settles what a process's bars count from. S03 depends on S02 because a shift, like
a construction, has a span with a before and an after, and S02 settles what holds there. S04 came last, from Poly's work on arrangements while M004 was being built. It belongs here
because it adds to the version 3 declaration, which is not released until M004 ships.
It depends on S03 only so that one slice at a time changes the same files.

### Slice M004/S01 — Lanes break off

**Depends:** M002/S03
**Validation:** format, doc-discipline, unit, asan, gcc, fixtures, schema, conformance
**Evidence:** evidence/M004-S01.md
**Plan:** M004-S01-plan.md
**Status:** done

**Definition of Done**

- [x] The design settles, and the user approves before code: what a process's bars count
      from, with and without an arrangement; what a process does when its passage is
      played again or cut short; which meter gives the bar; and the order in which
      several processes act on one lane
- [x] §3.4 no longer counts bars from the start of the spec or describes compiling to an
      engine's mechanisms
- [x] A document can say that named lanes are silent for a length of bars in every so
      many, and the hits inside a break are gone, with their accents
- [x] A lane the break does not name is unchanged
- [x] A break whose edges do not fall on a lane's pulses, or that is not shorter than
      what it repeats in, has one meaning or one refusal, each a case
- [x] Every version 1 and version 2 case passes unchanged
- [x] The process types not yet built are still reported as unsupported, by name
- [x] An engine declares which processes it performs, and one that lacks a process is
      told so by name
- [x] The two evaluators agree on every new case, and the README shows a break

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GS49 | What a process's bars count from, now that there are passages, is settled before code (§3.4) | `docs/language-design.md` | The slice's approved design | `done` |
| GS50 | Version 3 documents are read, and earlier versions keep their meaning (§4, §4.2) | `src/read.cpp`, `python/groovespec/reading.py`, `schema/groove-spec.schema.json` | Tokens `schema` and `conformance` over every earlier case and the slice's version 3 cases | `done` |
| GS51 | `break`: named lanes fall silent for a length in every so many bars | `src/evaluate.cpp`, `python/groovespec/patterns.py` | Token `conformance` over the slice's break cases | `done` |
| GS52 | An engine declares the processes it performs; a refusal names the one it lacks (§4.1) | `src/capabilities.cpp`, `python/groovespec/capabilities.py`, `schema/capabilities.schema.json` | Token `conformance` over the slice's capability cases | `done` |
| GS53 | A break is shown to a first reader | `README.md` | The README's example as a case, under token `conformance` | `done` |

### Slice M004/S02 — A pattern builds up and thins out

**Depends:** M004/S01
**Validation:** format, doc-discipline, unit, asan, gcc, fixtures, schema, conformance
**Evidence:** evidence/M004-S02.md
**Plan:** M004-S02-plan.md
**Status:** done

**Definition of Done**

- [x] The design settles, and the user approves before code: the order in which hits
      arrive and leave, how they are spread over the span, and what the lane plays before
      and after it
- [x] A construction goes from no hits to the lane's whole pattern over its span, and
      never plays a hit the pattern does not have
- [x] A reduction over the same span is defined by the same order, and the relation
      between the two is a named test
- [x] The state at any bar is computed without playing the bars before it
- [x] A span with fewer bars than hits, one with more, and a pattern with no hits are
      each a case
- [x] A hit keeps the accent level the whole pattern gives it
- [x] The result stays small however long the span is, or the evaluator refuses it by
      its own limit
- [x] The two evaluators agree on every new case, and the README shows a pattern building

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GS54 | `construction`: a lane gains its hits over a span (§3.4) | `src/evaluate.cpp`, `python/groovespec/patterns.py` | Token `conformance` over the slice's construction cases | `done` |
| GS55 | `reduction`: a lane loses its hits over a span (§3.4) | `src/evaluate.cpp`, `python/groovespec/patterns.py` | Token `conformance` over the slice's reduction cases; a law test under token `unit` | `done` |
| GS56 | A performance describes a lane that changes, so that an engine can start anywhere (§4.3) | `src/perform.cpp`, `python/groovespec/perform.py`, `include/groovespec/perform.h` | Tokens `conformance` and `unit` | `done` |
| GS57 | A pattern building up is shown to a first reader | `README.md` | The README's example as a case, under token `conformance` | `done` |

### Slice M004/S03 — One lane moves against another

**Depends:** M004/S02
**Validation:** format, doc-discipline, unit, asan, gcc, fixtures, schema, conformance
**Evidence:** evidence/M004-S03.md
**Plan:** M004-S03-plan.md
**Status:** done

**Definition of Done**

- [x] The design settles, and the user approves before code: whether the shift is made in
      whole pulses at stated moments, its direction, and whether accents move with the
      hits
- [x] A shift arrives at its stated offset at the end of its span and holds it, and from
      there the lane equals its pattern under `rotate`
- [x] A shift of 0, one of a whole period, and a negative one are each a case
- [x] A lane with a shift, a break and a construction has one result, by S01's order,
      and it is a case
- [x] The milestone's demo is a case
- [x] The two evaluators agree on every new case, and the README shows a lane shifting

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GS58 | `phase-shift-lock`: a lane moves to an offset over a span and holds it (§3.4) | `src/evaluate.cpp`, `python/groovespec/patterns.py` | Token `conformance` over the slice's shift cases | `done` |
| GS59 | Processes combine on one lane in one defined way, shown by the milestone's demo | `conformance/` | Token `conformance` over the demo and the combined case | `done` |
| GS60 | A lane shifting is shown to a first reader | `README.md` | The README's example as a case, under token `conformance` | `done` |
| GS61 | `konnakol-transform`. **Accepted:** the design names it and does not say what it does; it stays reserved | — | Reserved names, GS11 | `accepted` |
| GS62 | `korvai-cadence`. **Accepted:** the design names it and does not say what it does; it stays reserved | — | Reserved names, GS11 | `accepted` |
| GS63 | Poly performs processes. **Accepted here:** it changes Poly, so it belongs in Poly's ledger | Poly | Row in Poly's ledger | `accepted` |

### Slice M004/S04 — An engine says how long an arrangement it holds

**Depends:** M004/S03
**Validation:** format, doc-discipline, unit, asan, gcc, fixtures, schema, conformance
**Evidence:** evidence/M004-S04.md
**Plan:** M004-S04-plan.md
**Status:** done

**Definition of Done**

- [x] The design says how an engine declares the most passages and the most entries it
      holds, what counts, and where in the order the refusals come
- [x] A document with more of either than an engine declares is refused with the number it
      needs and the number the engine holds, and one with as many is not
- [x] An engine that says nothing has no limit, and declarations of versions 1 and 2 keep
      their meaning
- [x] The two evaluators agree on every new case

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GS64 | An engine that plays arrangements cannot say how many passages it can hold (raised from Poly's work, 2026-12-24; §4.1) | `src/capabilities.cpp`, `python/groovespec/capabilities.py`, `schema/capabilities.schema.json` | Token `conformance` over the slice's capability cases | `done` |
| GS65 | Nor how many entries of an arrangement it can hold (Poly's version 2 vision, which proposes limits on both; §4.1) | `src/capabilities.cpp`, `python/groovespec/capabilities.py`, `schema/capabilities.schema.json` | Token `conformance` over the slice's capability cases | `done` |
