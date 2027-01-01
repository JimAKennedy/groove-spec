---
class: gated
---

# M017 — report: A chord can be favoured in one line

Written at the review gate of `/jk:auto`, from the ledger, git and the decisions file, on branch
`milestone/M017-weights-by-sieve` at `cb3c031`. The next step is a person reading it and choosing whether
to run `/jk:ship`.

## M017 — A chord can be favoured in one line

A writer can say once that some notes are more likely than the rest, name the note that a sieve counts from, and
get exactly the notes that the long form gives.

**Demo:** A short piece in version 9 favours a triad with one `where`, and its sieves count from a named note. The same piece in
version 8, with every weight written out and every sieve turned by hand, gives the same MIDI file.

Ledger: `docs/plans/weights-by-sieve/ledger.md`

### Slices

| Slice | Title | Rows | Status |
|---|---|---|---|
| M017/S01 | The forms are tried on fresh models | WS01 | done |
| M017/S02 | A law can favour the notes of a sieve | WS02, WS03, WS04, WS05, WS06, WS07, WS08, WS09, WS10, WS11, WS12, WS13, WS14 (accepted), WS15 (accepted), WS16 (accepted) | done |
| M017/S03 | A sieve can count from a named note | WS17, WS18, WS19, WS20, WS21 | done |
| M017/S04 | The guide teaches both | WS22 | done |

### Definition of done

**M017/S01**

- [x] The brief, the models, the number of runs and the rule for scoring were fixed, and recorded with a date, before the first run
- [x] A large and a small model have each written the brief's weights several times in each form, every time from a fresh start and with the rules of one form only
- [x] The scoring script finds every mistake planted in answers made for its test, and none in a right answer
- [x] Every run is counted in the result, those that could not be read among them
- [x] The vision states the result for each form and each model, whichever way it went, and claims no more than the runs show
- [x] No brief and no answer is in the repository
- [x] The owner has decided, with the result in hand, to keep the form, change it or stop, and the decision is recorded

**M017/S02**

- [x] The design settles, and the owner approves before code: the form as S01 left it, when the weights are added up, and where each refusal points
- [x] Every document of an earlier version performs as before, and with its version raised to 9
- [x] A law for `pitch` can give weights with `where` and `else`, and the first item whose `in` contains a step gives its weight
- [x] For random scales, ranges and weights, a law with `where` performs exactly as the same law with its weights written out, in both evaluators
- [x] An `in` that contains none of the scale's steps is allowed, and never adds a step
- [x] A sum of 0 or above 2147483647 is refused by name, for each scale of a `then`, though it shows only when the sieves have been worked out
- [x] In a document of an earlier version the new form is malformed, as it is today
- [x] `groovespec page` says in words which notes a law favours

**M017/S03**

- [x] The design settles, and the owner approves before code: where an `origin` may stand, which one holds, and where each refusal points
- [x] For random lanes, notes and sieves, a sieve with an `origin` has exactly the steps of the same sieve turned by hand, in both evaluators
- [x] An `origin` can stand beside `from` in a statement and in a law, in an item of their `then`, and beside `in` in an item of `where`, and the nearest holds
- [x] An `origin` is refused by name where the lane has none to measure from, where the distance is not a whole number of the lane's units, and where there is nothing for it to count
- [x] The members of a scale have the numbers they had without the `origin`'s being written
- [x] A small public piece in the new form gives the same MIDI file, byte for byte, as the same piece with its weights written out and its sieves turned by hand, and a test holds it there
- [x] The owner's trial piece in the new form gives the same MIDI file, byte for byte, and the evidence records it without the piece

**M017/S04**

- [x] The chapter on scales has a spec that favours a chord, which the reader can play and change on the page
- [x] The chapter says when to name the note a sieve counts from, and shows one sieve used by two lanes that start on different notes
- [x] The reference pages have `where`, `else`, `weight` and `origin` in a law for `pitch`, with their refusals
- [x] The README says what version 9 adds

### Validation

Every token, run on the tree of the last commit of S04, before its evidence was added to it. `format`, `doc-discipline` and `references`
were run again on the commit.

| Token | Result |
|---|---|
| `unit` | exit 0: 100% tests passed out of 381 |
| `asan` | exit 0: 100% tests passed out of 381 |
| `gcc` | exit 0: 100% tests passed out of 381 |
| `wasm` | exit 0: 100% tests passed out of 382 |
| `fixtures` | exit 0: tests/fixtures/euclid.json is up to date tests/fixtures/sieves.json is up to date |
| `schema` | exit 0: check_schema: 53 examples, 33 documents and 2558 cases checked |
| `conformance` | exit 0: run_conformance: 2558 cases passed, and 157 specs of the guide compare_command: 2773 cases agree |
| `examples` | exit 0: 100% tests passed out of 3 |
| `guide` | exit 0: ℹ pass 110 ℹ fail 0 |
| `random` | exit 0: compare_random: 12000 specs, 0 differ; played written out too: 456 with times, 191 with origins, 205 with weights by pattern; 4463 performs, 2565 malformed, 1771 missing-capability, 1225 unknown-name, 1010 invalid-argument, 388 unsupported, 362 passage-length, 179 circular-name, 37 period-too-long |
| `format` | exit 0 |
| `doc-discipline` | exit 0 |
| `references` | exit 0 |
| `trial` | exit 0 |

CI has not run on these commits, and the branch has not been pushed.

### What a reader will notice

- A law for `pitch` can give its weights by pattern: `{"where": [{"weight": 6, "in": {"ref": "major_triad"}}], "else": 1}`. The first item that has a step gives its weight, and `else` must be there.
- An `origin` beside a sieve names the note it is counted from, so one sieve serves lanes that start on different notes. The nearest `origin` holds: an item's, then its law's or statement's, then the lane's.
- Both are version 9 of the language. Earlier versions play as they did, an engine's declaration has nothing new in it, and a result has its weights worked out for each step as before.
- `examples/pieces/two-chords.json` is a new piece in this form, for flute and cello, with its MIDI file.
- Chapter 18 of the guide has two new parts and an exercise, the page of refusals has five new examples, and the README has two new sections.

### To look at twice

- **An `origin` can be refused for having nothing to count.** In a law with no `from`, no `then` and no `where`, or a statement with no `from` and no `then`, it would do nothing, so it is an error and is not ignored.
- **`origin` in a law moves the weights too.** Each item of `where` with none of its own takes the law's. The `origin` of a change in `then` moves only that scale, and not the weights.
- **The trial did not show that models make fewer mistakes with the new form.** The owner kept the form in S01 because it keeps the formula.
- **Two evaluators, written apart.** The Python one was written from the design by a subagent that did not read the library. It agreed with every case, and its two questions are settled in the design and listed among the decisions.
- **Two faults that a test found.** In S03, `asan` caught an overflow for a distance of 2^63-1, which is mended. In S04 the guide's path for this chapter stopped at version 8, and now goes to 9.
- **The library's interface grew.** `Evaluator::within` has a fourth argument, which is 0 unless given, and `Choice`, `Law`, `Then` and `WeightPlace` have an `origin`, last in each.
- **The owner's trial piece** gives the same MIDI file in the new form, in both of its versions. It was compared outside the repository.
- **Poly was not looked at.** An engine with an earlier library refuses a version 9 spec as unsupported until it takes in the new one.

### Traceability

S01 is on `main` already, as the pull request "M017/S01: The forms are tried on fresh models". The commits of this branch:

- `4256b5a` Design M017/S02 and S03: weights by sieve, and an origin for a sieve — M017/S02
- `541c629` Plan M017/S02, S03 and S04 — M017/S02
- `d020807` M017/S02: a law gives its weights by sieve, in version 9 — M017/S02; WS02, WS03, WS04, WS05, WS06, WS07, WS08, WS10, WS11, WS12, WS13
- `29c6556` M017/S02: random specs give weights by sieve, and the slice is closed — M017/S02; WS09
- `92442a8` M017/S03: a sieve can count from a named note — M017/S03; WS18, WS19, WS20
- `9f1b545` M017/S03: random specs count from notes, and the slice is closed — M017/S03; WS17, WS21
- `cb3c031` M017/S04: the guide teaches weights by sieve and origins — M017/S04; WS22

**Untraced commits:** none.

## Decisions

The contents of `M017-decisions.md`.

### 2026-12-31 — assessing the vision

- **Q:** Does the trial with fresh models come before the building, or after it? — **A:** "yes - run the trial before building".
- **Q:** Where do the trial's briefs and the models' answers live? — **A:** "yes - keep the briefs and answers private in Investigations". The repository has the method, the scores and the scoring script.

### 2026-12-31 — planning M017/S01

- **Q:** Is the design of the trial approved: four sections and three instruments, one of which starts on C; two groups with the same brief, one with the version 8 rules and one with both additions; Claude Opus 5.6 and Claude Haiku 5.5, five fresh starts for each form; no tools; and the method fixed before the first run? — **A:** "yes - approved, 20 runs with no tools".
- **Decision:** the run covers S01 alone — **Why:** `/jk:auto` was given `M017/S01`, and S02 waits for the owner's decision on the result.
- **Decision:** a model is asked for the patterns and the twelve laws, and not for a whole document — **Why:** a slip in the rhythm or the frame would say nothing about the form of a weight.
- **Decision:** the group with the new forms has the old ones too — **Why:** so will a writer in version 9.
- **Decision:** weights in the same proportion count as right — **Why:** they draw notes with the same chances, and the brief gives only proportions.
- **Decision:** one short question that had nothing to do with the trial was put to Claude Haiku 5.5 first, beside the twenty runs — **Why:** to see that a run has no tools and is given none of this machine's instructions.
- **Deferred:** whether the form is kept, changed or dropped waits at `M017/S01` task 4 — **Why:** only the owner can say, with the result in hand.

### 2026-12-31 — M017/S01, task 4

- **Q:** With the result in hand, is the form kept, changed or dropped? — **A:** "yes - let's keep the form". The case for it is now that the formula is kept, and not that a writer makes fewer mistakes.
- **Decision:** the two counts made after the runs, of laws with no scale and of tokens, are in the vision as hints — **Why:** the method did not name them, so they show nothing by themselves.

### 2027-01-01 — planning M017/S02, S03 and S04

- **Q:** Which milestone does `/jk:auto` run? — **A:** "Version 9 (M017)".
- **Decision:** S02 and S03 are architectural and share one design, `M017-design.md`, and S04 is bounded — **Why:** an `origin` may stand inside a `where`, and S04 teaches what the other two settle.
- **Q:** Is the design for S02 and S03 approved, including the change to allow an `origin` in a law that has only a `then`? — **A:** "yes - approved, including the then-only origin".
- **Decision:** the Python evaluator is written by a subagent that reads the language design, the schemas, the cases and `python/`, and not the library — **Why:** two evaluators that agree say something only if neither was copied from the other.
- **Decision:** S02 updates only what the README says of the newest version, and S04 teaches the forms there — **Why:** a reader should not meet them before they are whole.

### 2027-01-01 — executing M017/S02, S03 and S04

- **Decision:** the words of a page for `where`, `else` and `origin` were written with the forms themselves, and not a task later as planned — **Why:** a test refuses a key that the page has no words for.
- **Decision:** in a law with an `origin`, a `pitch` with a `where` counts as something to count, though it lacks its `else`, and one with an `else` alone does not — **Why:** the design named the `where` and no more, and the writer of the Python evaluator asked. The missing `else` is then the fault that is told.
- **Decision:** the distance to a note must be within 64 bits, and a step's number in the turned sieve need not be — **Why:** a pattern has no end either way, so there is nothing to refuse.
- **Decision:** the guide's path *Chance and sieves* now goes to version 9 — **Why:** its chapter on scales teaches both forms.
