---
class: gated
---

# Weights by sieve — delivery ledger

Status: current (2027-01-01)

**Source:** docs/plans/weights-by-sieve/vision.md

Assessed on 2026-12-31 at `9c1b208`. The vision is the input, `docs/language-design.md` defines the language, and this
file is the plan of record. Milestones continue the numbers of the other ledgers, and rows are `WS`.

## Reconciliation

**Already satisfied:**

- A performance gives a law's weights by step, however they were written, so an engine is given nothing new (§4.3).
- A document of version 9 is answered with "reserved for a later version", and not called malformed.

**Partly satisfied:**

- The two evaluators are compared on random specs, which have none of the new forms.
- The vision's trial piece came out the same, byte for byte, from a script that turned the new form into the old one. No evaluator has read the new form.

**Contradicted by the current state:** nothing was found.

**Missing from the vision:**

- Weights are added up as the document is read. With `where` the sum is known only when the sieves have been worked out, so
  a sum of 0 or one too large has to be found, and refused, later than it is now.
- The trial piece is the owner's own and is not public, so the tests need a small piece that is.
- `groovespec page` says in words what a law does, and the guide has a chapter on scales. Neither was named.

Everything else is outstanding.

## Milestone M017 — A chord can be favoured in one line

**Vision:** A writer can say once that some notes are more likely than the rest, name the note that a sieve counts from, and
get exactly the notes that the long form gives.
**Branch:** milestone/M017-weights-by-sieve
**Status:** in-progress
**Demo:** A short piece in version 9 favours a triad with one `where`, and its sieves count from a named note. The same piece in
version 8, with every weight written out and every sieve turned by hand, gives the same MIDI file.

Both additions are version 9, since a version that has been released cannot gain constructs. That is why this is one milestone.

**Why the slices run in this order.** S02 depends on S01 because the trial may change the form, which costs little until it is
built and much once it is released. S03 depends on S02 because an `origin` may stand in an item of `where`, and because S02 starts
version 9. S04 depends on S03 because the chapter teaches both.

**What is private.** The trial's briefs and the models' answers are kept by the owner, outside the repository. The
repository has the method, the scores and the script that gives them. So a reader can see how the result was reached, and cannot
work it out again from the answers.

### Slice M017/S01 — The forms are tried on fresh models

**Validation:** format, doc-discipline, trial
**Plan:** M017-S01-plan.md
**Evidence:** evidence/M017-S01.md
**Status:** done

**Definition of Done**

- [x] The brief, the models, the number of runs and the rule for scoring were fixed, and recorded with a date, before the first run
- [x] A large and a small model have each written the brief's weights several times in each form, every time from a fresh start and with the rules of one form only
- [x] The scoring script finds every mistake planted in answers made for its test, and none in a right answer
- [x] Every run is counted in the result, those that could not be read among them
- [x] The vision states the result for each form and each model, whichever way it went, and claims no more than the runs show
- [x] No brief and no answer is in the repository
- [x] The owner has decided, with the result in hand, to keep the form, change it or stop, and the decision is recorded

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| WS01 | Whether models make fewer mistakes with the shorter form has not been tried (vision, *How we would know*, 4) | `tools/`, `tests/`, `docs/plans/weights-by-sieve/` | Token `trial` for the script; the result in the slice's evidence; the owner's decision in `M017-decisions.md` | `done` |

### Slice M017/S02 — A law can favour the notes of a sieve

**Depends:** M017/S01
**Validation:** format, doc-discipline, unit, asan, gcc, wasm, fixtures, schema, conformance, examples, guide, random, references
**Plan:** M017-S02-plan.md
**Evidence:** evidence/M017-S02.md
**Status:** in-progress

**Definition of Done**

- [ ] The design settles, and the owner approves before code: the form as S01 left it, when the weights are added up, and where each refusal points
- [ ] Every document of an earlier version performs as before, and with its version raised to 9
- [ ] A law for `pitch` can give weights with `where` and `else`, and the first item whose `in` contains a step gives its weight
- [ ] For random scales, ranges and weights, a law with `where` performs exactly as the same law with its weights written out, in both evaluators
- [ ] An `in` that contains none of the scale's steps is allowed, and never adds a step
- [ ] A sum of 0 or above 2147483647 is refused by name, for each scale of a `then`, though it shows only when the sieves have been worked out
- [ ] In a document of an earlier version the new form is malformed, as it is today
- [ ] `groovespec page` says in words which notes a law favours

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| WS02 | `where` and `else` give weights to the steps of a sieve (*The rule for weights*) | `docs/language-design.md`, `src/`, `python/groovespec/`, `schema/` | Tokens `schema` and `conformance` over the slice's cases | `open` |
| WS03 | The first item that matches gives the weight, and `else` must be there (*The rule for weights*) | `src/`, `python/groovespec/`, `schema/` | Token `conformance` over the slice's cases | `open` |
| WS04 | `where` never adds a step, and an `in` that matches nothing is allowed (*The rule for weights*; *Decided*, 3) | `src/`, `python/groovespec/` | Token `conformance` over the slice's cases | `open` |
| WS05 | The sum keeps its bounds, for each scale of a `then`. It can no longer be found as the document is read | `src/`, `python/groovespec/` | Token `conformance` over the refused cases; token `random` | `open` |
| WS06 | With `then`, the `where` is read anew against each scale (*The rule for weights*) | `src/`, `python/groovespec/` | Token `conformance` over the slice's cases | `open` |
| WS07 | Version 9 is read, `schemaVersion` stays an integer, and the release is 9.0.0 (*Decided*, 4) | `src/`, `python/groovespec/`, `schema/`, `README.md` | Tokens `schema` and `conformance` | `open` |
| WS08 | No earlier document changes (*How we would know*, 1) | `conformance/`, `tools/` | Token `conformance`, no existing result changed, and every case that performs raised to 9 | `open` |
| WS09 | The short and the long form draw the same steps (*The rule for weights*; *How we would know*, 2). Partly there: random specs are compared, without the new form | `tools/compare_random.py` | Token `random`, seen failing on a planted difference | `open` |
| WS10 | The operators of each `in` are counted after those of `from`, with no new capability key (*What else they touch*) | `src/`, `python/groovespec/`, `tools/groovespec/` | Token `conformance` over the capability cases | `open` |
| WS11 | A bad `weight`, an empty `where` and a sum out of bounds are each refused at the value at fault (*What else they touch*) | `src/`, `python/groovespec/`, `schema/` | Token `conformance` over the refused cases | `open` |
| WS12 | An engine is given the weights by step, as now (*What else they touch*). It holds today and has to stay so | `src/`, `python/groovespec/` | Token `conformance`, a law in each form giving one performance | `open` |
| WS13 | `groovespec page` describes the new form. Not in the vision | `tools/groovespec/` | Token `unit` | `open` |
| WS14 | Weights that move. **Accepted:** the sums of an exact draw outgrow the 32 bits that a choice uses, so it needs a proposal of its own, and the form leaves room for it (*What it does not do*) | — | Decided by the owner on 2026-12-31 | `accepted` |
| WS15 | The same form for voices, lengths and marks. **Accepted:** their weights are few and have names, so there is nothing to shorten (*What it does not do*) | — | Stated in the vision | `accepted` |
| WS16 | The other forms, a favourite and a mixture. **Accepted:** the first allows one group only and could be added later, and the second says something else (*Other ways to write it*) | — | Decided by the owner on 2026-12-31 | `accepted` |

### Slice M017/S03 — A sieve can count from a named note

**Depends:** M017/S02
**Validation:** format, doc-discipline, unit, asan, gcc, wasm, fixtures, schema, conformance, examples, guide, random, references
**Plan:** M017-S03-plan.md
**Evidence:** evidence/M017-S03.md
**Status:** open

**Definition of Done**

- [ ] The design settles, and the owner approves before code: where an `origin` may stand, which one holds, and where each refusal points
- [ ] For random lanes, notes and sieves, a sieve with an `origin` has exactly the steps of the same sieve turned by hand, in both evaluators
- [ ] An `origin` can stand beside `from` in a statement and in a law, in an item of their `then`, and beside `in` in an item of `where`, and the nearest holds
- [ ] An `origin` is refused by name where the lane has none to measure from, where the distance is not a whole number of the lane's units, and where there is nothing for it to count
- [ ] The members of a scale have the numbers they had without the `origin`'s being written
- [ ] A small public piece in the new form gives the same MIDI file, byte for byte, as the same piece with its weights written out and its sieves turned by hand, and a test holds it there
- [ ] The owner's trial piece in the new form gives the same MIDI file, byte for byte, and the evidence records it without the piece

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| WS17 | `origin` says from which note a sieve counts (*The rule for origins*; *Decided*, 2) | `docs/language-design.md`, `src/`, `python/groovespec/`, `schema/` | Tokens `schema` and `conformance` over the slice's cases; token `random` | `open` |
| WS18 | The distance is a whole number of the lane's units, never rounded, and the lane must have an origin (*The rule for origins*) | `src/`, `python/groovespec/` | Token `conformance` over the refused cases | `open` |
| WS19 | An item with no `origin` takes that of the law or statement, and that one the lane's (*The rule for origins*) | `src/`, `python/groovespec/` | Token `conformance` over the slice's cases | `open` |
| WS20 | A law with no `from` may have an `origin` only when it has a `where` (*The rule for origins*) | `src/`, `python/groovespec/`, `schema/` | Token `conformance` over the refused cases | `open` |
| WS21 | A piece in the new form is the same piece (*How we would know*, 3). Partly there: a script did it, and no evaluator has. The vision's piece is not public | `examples/` | Token `examples` for the public piece; the owner's compared by hand, in the slice's evidence | `open` |

### Slice M017/S04 — The guide teaches both

**Depends:** M017/S03
**Validation:** format, doc-discipline, schema, conformance, guide, references
**Plan:** M017-S04-plan.md
**Evidence:** evidence/M017-S04.md
**Status:** open

**Definition of Done**

- [ ] The chapter on scales has a spec that favours a chord, which the reader can play and change on the page
- [ ] The chapter says when to name the note a sieve counts from, and shows one sieve used by two lanes that start on different notes
- [ ] The reference pages have `where`, `else`, `weight` and `origin` in a law for `pitch`, with their refusals
- [ ] The README says what version 9 adds

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| WS22 | The guide and the reference teach the new forms. Not in the vision | `docs/guide/`, `docs/reference/`, `README.md` | Tokens `guide`, `conformance` and `doc-discipline` | `open` |
