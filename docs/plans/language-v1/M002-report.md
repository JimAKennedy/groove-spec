---
class: gated
---

# M002 — report: A spec has a meter and an arrangement

Written at the review gate of `/jk:auto`, from the ledger, git and the decisions file, on branch `milestone/M002-accents-meter-arrangement` at `96afc76`. The next step is a person reading it and choosing whether to run `/jk:ship`.

## M002 — A spec has a meter and an arrangement

A person can say where a groove's strong beats are, which hits stress
them and how strongly, and lay the groove out as passages of given lengths; anyone
can compute exactly when every hit falls and at what accent level, without reading
Poly.

**Demo:** A 4/4 spec whose hats take major accents on beat 1 and minor accents on
beat 3 from the meter, played through an arrangement of A for 8 bars, B for 12 and
A for 4, whose passages start at pulses 0, 128 and 320; and a passage in 7/8
counted 2+2+3. Both evaluators give the same result.

Ledger: `docs/plans/language-v1/ledger.md`

### Slices

| Slice | Title | Rows | Status |
|---|---|---|---|
| M002/S01 | Accents have levels | GS28, GS29, GS30, GS31, GS32; accepted here: GS33 | done |
| M002/S02 | A spec has a meter | GS34, GS35, GS36, GS37, GS38 | done |
| M002/S03 | A groove is an arrangement of passages | GS39, GS40, GS41, GS42, GS43, GS44, GS46; accepted here: GS45 | done |

### Definition of done

**M002/S01**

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

**M002/S02**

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

**M002/S03**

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

### Validation

Every token of `.jk/validations.yml`, and the WASM build that CI also requires, run on `96afc76` with a clean tree.

| Token | Command | Result |
|---|---|---|
| format | `pre-commit run --all-files` | every hook passed |
| doc-discipline | `GITHUB_BASE_REF=main jk-standards all` | pass |
| unit | CMake debug build, then `ctest` | 100% tests passed out of 190 |
| asan | the same under address and undefined-behaviour sanitizers | 100% tests passed out of 190 |
| fixtures | `python3 tools/make_fixtures.py --check` | up to date |
| schema | `python3 tools/check_schema.py` | 25 examples, 33 documents and 449 cases checked |
| conformance | `python3 tools/run_conformance.py` | 449 cases passed |
| CI job `wasm` | Emscripten release build, then `ctest` | 100% tests passed out of 188 |

The branch has not been pushed, so CI has not run on it. MSVC on Windows, which treats warnings as errors, has not compiled it, nor has the GCC on Linux that CI uses. Locally it builds, and passes every test, with Apple Clang, Emscripten, and GCC 16 with warnings as errors. `evidence/M002-S01.md`, `evidence/M002-S02.md` and `evidence/M002-S03.md` record each task's runs.

### Open: for a person to decide

**A small document can make `read` use a great deal of memory.** Each reserved construct is reported with its full pointer, and the pointer holds the name of the pattern or passage it is in, whose length nothing limits. In a probe, a document of 220 KB, with a pattern name of 60,000 characters and 10,000 uses of `archetype`, peaked at 1,269 MB. Version 1 does this on `main` today, through pattern names; passages add a second way to it. `read` takes no limits, so a caller can only limit the size of the text.

It was left because each fix is a choice. A limit on the length of a name, 64 characters say, is the simplest, but it is a rule of the language and would refuse documents that version 1 accepts. A limit on how many problems `read` reports belongs to the evaluator, but the design says every reserved construct is reported.

### Worth a second look

- `python/groovespec` has no limits of its own, so a hostile document can exhaust it or make it raise. It is the check on the language, not something to run on documents from strangers.
- The calls made while executing, without asking, are the last section of the decisions below.

### Traceability

`git log --grep="Slice: " 3ed9872..HEAD` finds 11 of the branch's 12 commits. 3ed9872 is the merge base with `main`.

- `7c2fa31` Design M002's three slices, and plan the first — Slice: M002/S01
- `0577348` Give each hit an accent level instead of a flag — Slice: M002/S01
- `fe79d5a` Read version 2, whose accents are an ordered list — Slice: M002/S01; Rows: GS28, GS29, GS30, GS31
- `77330a5` Show major and minor accents in the README — Slice: M002/S01; Rows: GS32
- `d6127cb` Plan the meter slice — Slice: M002/S02
- `369c39c` Give a spec a meter, and let accents name its levels — Slice: M002/S02; Rows: GS34, GS35, GS36, GS37
- `4d0fa3a` Show meter in the README, and close the slice — Slice: M002/S02; Rows: GS38
- `207c4e4` Plan the arrangement slice — Slice: M002/S03
- `13c10ea` Lay a groove out as an arrangement of passages — Slice: M002/S03; Rows: GS39, GS40, GS41, GS42, GS43, GS46
- `0d98c69` Show an arrangement in the README, and close the slice — Slice: M002/S03; Rows: GS44
- `96afc76` Count all the work a meter and a passage ask for — Slice: M002/S03

Untraced:

- `6aa7cf8` Record that Poly's M001 is done, so M002 can start

### Decisions

The contents of `M002-decisions.md`:

Append-only. Every question asked while planning and executing M002, its answer,
and every choice made on the user's behalf.

#### 2026-12-23 — planning M002/S01, M002/S02, M002/S03

- **Q:** The vision (decision 8) says meter and arrangement are built after Poly
  performs version 1, but the ledger makes M002 depend only on M001. Should M002 go
  ahead now? — **A:** Poly first. The run stops, and the next work is a ledger in
  Poly's repository for performing version 1 specs.
- **Q:** How should a meter's levels be written, and how does a lane's accent refer
  to them? — **A:** Named levels. An accent says
  `[{"meter": "bar"}, {"meter": "half"}]`. A level named `bar` is required and
  defines the bar's length, so a hypermeter level can sit above it.
- **Q:** When a document has an arrangement, where are the `play` statements
  written? — **A:** Only inside passages. A document has either top-level
  statements, or passages and an arrangement. A lane a passage does not list is
  silent in it.
- **Q:** How is a passage's length given in the arrangement? — **A:** In bars, or in
  a named lane's pulses: `{"bars": 8}` or `{"pulses": 40, "of": "b1"}`.

**Deferred** until M002 resumes, at the boundary before S01's design is approved:

- Cases `newer-version` and `newer-version-before-stray-key` expect `schemaVersion`
  2 to be refused, which contradicts M002 adding version 2. Proposed: both move to
  version 3.
- How a result gives each hit's accent level while every version 1 case stays
  unchanged. Proposed: `accented` stays, and a list beside it gives each accented
  hit's level.
- The rest of the vision's open questions on passages. Proposed: no repeat count,
  since a passage can be named again; pattern names shared by the whole document; a
  lane's pulse the same in every passage; `section` stays reserved.

#### 2026-12-23 — planning M002/S01, M002/S02, M002/S03, resumed

Poly's M001 is done, so the hold is over. The three deferred points are settled here.

- **Q:** When a document has an arrangement, what should a performance contain? —
  **A:** Loops plus starts: each passage once, as repeating lanes, then the order with
  each start and length in whole notes. A library function gives each hit's time.
- **Q:** Accept the three deferred points as proposed? — **A:** All three. The
  `newer-version` cases move to version 3; results keep `accented` and may add
  `levels`; passages have no repeat count, share pattern names and keep each lane's
  pulse, and `section` stays reserved.
- **Q:** How should an engine say what it supports from version 2? — **A:** A version 2
  declaration with `accentLevels` and `arrangement`. The second is an addition to S03,
  so the slice gains a row and a definition-of-done line.
- **Q:** Are the three designs approved? — **A:** All three.
- **Decision:** all three slices are architectural — **Why:** each changes the language
  and what both evaluators return.
- **Decision:** S02 and S03 are planned at their boundaries — **Why:** their plans name
  code that the slice before them writes, and nothing is left to ask.
- **Decision:** the Python evaluator is changed by someone who has not seen the C++ —
  **Why:** that is what makes the two agreeing mean something, as in M001.

#### 2026-12-23 — executing M002/S02 and M002/S03

Calls made without asking, where the approved designs left a detail open and an existing
rule of the language settled it.

- **Decision:** the rule on `bar` is judged as soon as that level is evaluated, before
  the levels after it — **Why:** evaluation reports the first problem met.
- **Decision:** a document with the wrong set of `statements`, `passages` and
  `arrangement` is refused at the root, and an entry with the wrong set of length keys at
  the entry — **Why:** a missing key is already the fault of the object that lacks it.
- **Decision:** `bars` with no meter in force is judged once the entry's values are read
  — **Why:** it depends on which passage the entry names, which may be written second.
- **Decision:** `maxLanes` is compared with the lanes declared, as before, however few
  each passage plays — **Why:** §4.1 already counts declared lanes.
- **Decision:** a time beyond 64 bits is `period-too-long` with `needs` 0, and an entry
  with more hits than the work limit is refused by the C++ function that lists them —
  **Why:** a short document can ask for an arrangement that lasts for ever.
- **Decision:** a passage that no entry names has its capabilities checked too — **Why:**
  the design says each passage is checked, and an unused named pattern is evaluated.
