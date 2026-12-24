---
class: gated
---

# M004 — report: A groove can change over time

Written at the review gate of `/jk:auto`, from the ledger, git and the decisions file, on branch `milestone/M004-grooves-change` at `2eb9775`. The next step is a person reading it and choosing whether to run `/jk:ship`.

## M004 — A groove can change over time

A person can write that lanes break off every so many bars, that a pattern
builds up or thins out, and that one lane slides against another; anyone can compute
exactly which pulses are hit at every moment, without reading Poly.

**Demo:** A 4/4 spec whose toms build up to their pattern over 8 bars, whose cymbals
break for the last bar of every 8, and whose second cymbal then moves one pulse against
the first. Both evaluators give the same hits at every pulse.

The demo is the conformance case `groove-that-changes`.

Ledger: `docs/plans/language-v1/ledger.md`

### Slices

| Slice | Title | Rows | Status |
|---|---|---|---|
| M004/S01 | Lanes break off | GS49, GS50, GS51, GS52, GS53 | done |
| M004/S02 | A pattern builds up and thins out | GS54, GS55, GS56, GS57 | done |
| M004/S03 | One lane moves against another | GS58, GS59, GS60, GS61 (accepted), GS62 (accepted), GS63 (accepted) | done |
| M004/S04 | An engine says how long an arrangement it holds | GS64, GS65 | done |

### Definition of done

**M004/S01**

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

**M004/S02**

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

**M004/S03**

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

**M004/S04**

- [x] The design says how an engine declares the most passages and the most entries it
      holds, what counts, and where in the order the refusals come
- [x] A document with more of either than an engine declares is refused with the number it
      needs and the number the engine holds, and one with as many is not
- [x] An engine that says nothing has no limit, and declarations of versions 1 and 2 keep
      their meaning
- [x] The two evaluators agree on every new case

### Validation

Every token the slices name, run on `2eb9775` with a clean tree, and the WASM build that CI also requires.

| Token | Command | Result |
|---|---|---|
| format | `pre-commit run --all-files` | every hook passed |
| doc-discipline | `GITHUB_BASE_REF=main jk-standards all` | pass |
| unit | CMake debug build, then `ctest` | 100% tests passed out of 212 |
| asan | the same under address and undefined-behaviour sanitizers | 100% tests passed out of 212 |
| gcc | the same with GCC | 100% tests passed out of 212 |
| fixtures | `python3 tools/make_fixtures.py --check` | up to date |
| schema | `python3 tools/check_schema.py` | 28 examples, 33 documents and 732 cases checked |
| conformance | `python3 tools/run_conformance.py` | 732 cases passed |
| CI job `wasm` | Emscripten release build, then `ctest` | 100% tests passed out of 210 |

The branch has not been pushed, so CI has not run on it: neither Windows nor Linux has built it. Each slice's file under `evidence/` has its runs and the deliberate mistakes tried.

### Worth a second look

- **One slice was added on the way.** M004/S04 came from Poly's feedback. It limits entries as well as passages, because Poly's version 2 vision asks for both. That vision also proposes a greatest length for an arrangement, which is not here.
- **The period an engine is checked against can grow.** `euclid [4, 16]` needs 4 steps alone and 16 under a construction that brings its hits in one at a time. This refines the approved design, which said the period stayed the lane's own. Otherwise an engine with 4 steps would accept the spec and play it wrong.
- **A hit can be missed or heard twice where a lane moves.** That follows from moving in whole pulses at a bar line, as approved, and §3.4 says so.
- **Engines are asked for more than `sounds`.** A case may state the accent level of each pulse, so a runner needs a way to ask for it.
- **Poly plays no arrangement yet,** so only this repository's two evaluators have tested that a process counts its bars from the start of each entry. The ledger says that the two are developed alongside one another, and what Poly does not perform yet.
- **Three files from earlier versions changed.** The cases `newer-version` and `newer-version-before-stray-key`, and the document `unsupported/newer-version.json`, now use version 4 as the unknown one, since version 3 exists. Every other earlier case is unchanged.
- **The Python evaluator has no limits of its own.** A shift that is huge in both bars and pulses would exhaust its memory. The library refuses it as `too-much-work`.
- **The bodies of the first 13 commits leave a blank line** before `Co-Authored-By`, so git's own trailer parser does not see `Slice:` in them. The search below, which `/jk:ship` uses, does.

### Traceability

`git log --grep="Slice: " c578864..2eb9775` finds 14 of the branch's 14 commits. c578864 is the merge base with `main`.

- `9bcfe7b` Design M004/S01: lanes break off — Slice: M004/S01
- `c5b930a` Design M004/S02 and S03, and record the approval — Slice: M004/S01
- `3b45204` Plan M004/S01 — Slice: M004/S01
- `5ff2f77` Lanes break off: schemaVersion 3 and the break process — Slice: M004/S01; Rows: GS49, GS50, GS51, GS52
- `c794f1a` Show a break in the README and close M004/S01 — Slice: M004/S01; Rows: GS53
- `6d41aa1` Plan M004/S02 — Slice: M004/S02
- `4710c06` Lanes build up and thin out: the construction and reduction processes — Slice: M004/S02; Rows: GS54, GS55, GS56
- `6fe2054` Show a build in the README and close M004/S02 — Slice: M004/S02; Rows: GS57
- `9b51545` Plan M004/S03 — Slice: M004/S03
- `0202f70` Add M004/S04: an engine says how many passages it holds — Slice: M004/S04
- `d346d36` Lanes move against each other: the phase-shift-lock process — Slice: M004/S03; Rows: GS58, GS59
- `d10f81b` Show a shift in the README and close M004/S03 — Slice: M004/S03; Rows: GS60
- `011edef` Plan M004/S04 — Slice: M004/S04
- `2eb9775` An engine says how many passages and entries it holds — Slice: M004/S04; Rows: GS64, GS65

Untraced: none.

### Decisions

The contents of `M004-decisions.md`:

Append-only. Every question asked while planning and executing M004, its answer,
and every choice made on the user's behalf.

#### 2026-12-24 — planning M004/S01

- **Q:** M004 is held until Poly performs version 2 specs, and Poly does not yet perform
  arrangements or more than one accent level. Keep the hold or lift it? — **A:** Leave the
  note as it is; the user will report when Poly completely supports version 2. Merge the
  ledger and move to the next milestone.
- **Decision:** the design of S01 is written now — **Why:** M004 is the next milestone,
  and a design commits no code.
- **Decision:** the slice is architectural — **Why:** it changes the language and what both
  evaluators return.

#### 2026-12-24 — planning M004/S01, M004/S02, M004/S03

- **Q:** In what order do a lane's hits arrive when a pattern builds up, and leave in
  reverse when it thins out? — **A:** Earliest first.
- **Q:** Does a phase shift move in whole-pulse jumps or slide smoothly? — **A:**
  Whole-pulse jumps, at the start of a bar.
- **Q:** Are the three designs approved, with bars counting from the start of the passage
  each time it plays, and is M004 built now, before Poly plays arrangements and multiple
  accent levels? — **A:** Approved; build all now. If Poly later exposes a flaw in
  passages, some of M004 may need rework.
- **Decision:** the ledger's note that M004 is held stays as written — **Why:** the user
  asked for that; the answer above is what lets the work start.
- **Decision:** S02 and S03 are planned at their boundaries — **Why:** their plans name
  code that the slice before them writes, and nothing is left to ask.
- **Decision:** the Python evaluator is changed by someone who has not seen the C++ —
  **Why:** that is what makes the two agreeing mean something, as in M001 to M003.

#### 2026-12-24 — executing M004/S01

Calls made without asking, where the approved design left a detail open and an existing
rule of the language settled it.

- **Decision:** a stray key in `every` or `length` is refused at its own value — **Why:**
  §4.2 already says so of every object.
- **Decision:** a process of a reserved type is unsupported even where no meter is in
  force — **Why:** a reserved construct's content is not read.
- **Decision:** the missing meter is reported at the `bars` of `every`, whichever length is
  written first — **Why:** one place for one fault.
- **Decision:** a process has its capability checked even where it has no effect — **Why:**
  §4.1 does the same for an accent that meets no hit.

#### 2026-12-24 — planning M004/S02

- **Decision:** the period checked against an engine's `maxPeriod` counts when each hit
  arrives or leaves, as well as the hits and their levels — **Why:** the approved design
  says the period is still the lane's own, but `euclid [4, 16]` repeats every 4 pulses, and an
  engine with 4 steps would hold its four hits as one and could not bring them in one at
  a time. It would accept the spec and play it wrong, which principle 10 rules out.
- **Decision:** an item of `span` of the wrong type is refused at that item, not at `span`
  — **Why:** §4.2 already says so of every array.

#### 2026-12-24 — planning M004/S03

- **Decision:** a case may state the accent level at which each pulse sounds, and each
  evaluator can be asked for it — **Why:** the approved design moves accents with the hits,
  and without this no case could tell whether an evaluator does.
- **Decision:** a shift does not change the period checked against `maxPeriod` — **Why:**
  every hit moves alike, so the lane repeats after as many pulses as before.

#### 2026-12-24 — adding M004/S04

- **From the user:** feedback from Poly's work on version 2, to be addressed in this
  milestone: "groove-spec also has a gap here: an engine can say whether it plays
  arrangements, but not how many passages it can hold."
- **Decision:** a fourth slice, after S03 — **Why:** it changes no process, so adding it to
  S03 would widen that slice.

#### 2026-12-24 — planning M004/S04

- **Decision:** the slice limits entries as well as passages — **Why:** the feedback names
  passages. Poly's version 2 vision, which it comes from, says that a declaration can state
  neither passages nor entries, and proposes limits on both.
- **Decision:** a limit on an arrangement's length in time is left out — **Why:** neither
  the feedback nor that sentence of the vision asks for it. For the user to raise if Poly
  needs it.
- **Decision:** every passage counts, one that no entry names included — **Why:** §3.7
  evaluates and checks those as it does the others.
- **Decision:** an engine that performs no arrangement is not also told of the two limits —
  **Why:** §4.1 does the same for `accent` and its levels.

#### 2026-12-24 — reviewing M004

- **From the user:** the ledger's note that M004 is held should say what the situation is:
  groove-spec and Poly are developed alongside one another, so some of what M004 delivers
  may not work with Poly yet. This replaces the earlier answer to leave the note as it is.
