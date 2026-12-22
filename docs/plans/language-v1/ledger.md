---
class: gated
---

# Groove spec, version 1 — delivery ledger

Status: current (2026-12-22)

**Source:** docs/plans/language-v1/vision.md

Assessed on 2026-12-21. The vision is the input and `docs/language-design.md`
defines the language; this file is the plan of record. Section numbers in the
rows refer to the language design.

## Reconciliation

The repository holds documents and no code, so nothing asked for is already
satisfied. The design settles what each construct means, and nothing yet proves
that it can be built as written. The vision's
decisions on repository, evaluator language and accents are taken; the name is
still a working one.

The vision proposes five milestones. **Only the first is in this ledger.** The
second changes Poly and gets its own ledger there. The other three are recorded as
accepted rows in the last slice, because the ledger format has no milestone-level
row.

## Milestone M001 — A rhythm has a written form with one meaning

**Vision:** A person can write a rhythm as a short document that states its
structure, and anyone can compute exactly which pulses it hits and which of those
are accented, without reading Poly.
**Branch:** milestone/M001-pattern-language
**Status:** in-progress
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
**Status:** in-progress

**Definition of Done**

- [ ] Conformance cases are JSON files that need no C++ to use, each pairing a
      document with its expected hits and accents or its expected refusal
- [ ] The C++ library passes every case
- [ ] A second evaluator that contains no C++ and shares no code with the first
      passes every case
- [ ] *Psappha*'s opening is a case, and the published source its formula was
      checked against is named in the case
- [ ] The README takes a reader from an empty file to a working spec with accents

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GS14 | Conformance cases any implementation can run | `conformance/` | Token `conformance`; test `Conformance.AllCases` | `open` |
| GS15 | *Psappha* is written as its formula, with its other layers as relationships to the first | `conformance/psappha.json` | Case `psappha`, whose `source` field names the publication | `open` |
| GS16 | A person writing by hand is the first reader | `README.md` | The README's example is case `readme`, extracted by the `conformance` token | `open` |
| GS17 | Poly performs a spec, including the fix for complements of fixed patterns. **Accepted here:** it changes Poly, and a milestone lands on one branch, so it gets a ledger in Poly's repository | Poly | Row in Poly's ledger | `accepted` |
| GS18 | Lanes relate and grooves change. **Accepted:** the vision puts it after Poly's milestone | — | Reserved names, GS11 | `accepted` |
| GS19 | A spec states what it is aiming for. **Accepted:** needs measurement definitions that do not exist | — | Reserved names, GS11 | `accepted` |
| GS20 | A spec states a probability law, or a probabilistic transition. **Accepted:** later milestone | — | Reserved names, GS11 | `accepted` |
| GS21 | Turning prose into specs. **Accepted:** out of scope | — | Vision, Out of scope | `accepted` |
| GS22 | A readable text notation. **Accepted:** waits until people have written enough JSON to show what is tedious | — | Vision, Out of scope | `accepted` |
| GS23 | Graded dynamics. **Accepted:** version 1 has accents only | — | Language design §10, question 5 | `accepted` |
| GS24 | Mapping lanes to sounds. **Accepted:** belongs to the engine | — | Vision, Out of scope | `accepted` |
| GS25 | Pitch. **Accepted:** not provided, and not prevented | — | Vision, Out of scope | `accepted` |
| GS26 | Replacing Poly's saved state. **Accepted:** a spec is not a preset format | — | Vision, Out of scope | `accepted` |
| GS27 | A final name. **Accepted:** "Groove spec" stands until someone proposes better | — | Vision, decision 4 | `accepted` |
