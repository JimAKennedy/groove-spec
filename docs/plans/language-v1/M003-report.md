---
class: gated
---

# M003 — report: A name has a greatest length

Written at the review gate of `/jk:auto`, from the ledger, git and the decisions file, on branch `milestone/M003-name-limit` at `58d8d3e`. The next step is a person reading it and choosing whether to run `/jk:ship`.

## M003 — A name has a greatest length

A short document cannot make a reader use a great deal of memory through
the length of its names, and the length allowed is a rule of the language that a
person can look up.

**Demo:** A document whose pattern name has 128 characters is read; the same document
with one more character is refused as malformed, with the location of the name. Both
evaluators agree.

Ledger: `docs/plans/language-v1/ledger.md`

### Slices

| Slice | Title | Rows | Status |
|---|---|---|---|
| M003/S01 | Names have at most 128 characters | GS47, GS48 | done |

### Definition of done

**M003/S01**

- [x] The design states the limit, the names it covers (lane, pattern, passage and
      meter level) and the `schemaVersion`s it applies to
- [x] A name of 128 characters is read and one of 129 is refused as malformed, for
      each kind of name, where it is declared and where it is referred to
- [x] The schema and both evaluators agree on every new case
- [x] Every existing conformance case passes unchanged
- [x] The document from M002's report is refused, and its peak memory, before and
      after, is in the evidence, with that of the same document using a name of 128
      characters

### Validation

Every token the slice names, run on `58d8d3e` with a clean tree, and the WASM build that CI also requires.

| Token | Command | Result |
|---|---|---|
| format | `pre-commit run --all-files` | every hook passed |
| doc-discipline | `GITHUB_BASE_REF=main jk-standards all` | pass |
| unit | CMake debug build, then `ctest` | 100% tests passed out of 191 |
| asan | the same under address and undefined-behaviour sanitizers | 100% tests passed out of 191 |
| fixtures | `python3 tools/make_fixtures.py --check` | up to date |
| schema | `python3 tools/check_schema.py` | 25 examples, 33 documents and 462 cases checked |
| conformance | `python3 tools/run_conformance.py` | 462 cases passed |
| CI job `wasm` | Emscripten release build, then `ctest` | 100% tests passed out of 189 |

The WASM build ran just before the commit, on the same code. The branch has not been pushed, so CI has not run on it: neither Windows nor Linux has built it. `evidence/M003-S01.md` has the runs, the wrong versions tried, and the memory measurements.

### Worth a second look

- **The limit refuses documents that `v1.0.0` and `v2.0.0` read,** version 1 documents included. That was decided, and so was the number `v2.1.0`; strict semantic versioning would call it 3.0.0. The release notes should say it.
- **One M002 test changed.** `Arrangement.LongNamesAreCounted` read a document with a passage name of 20,000 characters, which is now refused. It lengthens the name after reading instead, and still fails when the work it tests is not counted.
- **A document built in code is not checked** for the length of its names, as it is not checked for their form.
- **Many problems still cost memory in proportion to their number.** 10,000 reserved constructs under a name of 128 characters take 13 MB from 160 KB of text. A caller that reads files from strangers should still limit their size.

### Traceability

`git log --grep="Slice: " bd55981..HEAD` finds 3 of the branch's 3 commits. bd55981 is the merge base with `main`.

- `bf82df1` Add M003: a name has at most 128 characters — Slice: M003/S01
- `096e975` Plan the name limit — Slice: M003/S01
- `58d8d3e` Refuse a name of more than 128 characters — Slice: M003/S01; Rows: GS47, GS48

Untraced: none.

### Decisions

The contents of `M003-decisions.md`:

Append-only. Every question asked while planning and executing M003, its answer,
and every choice made on the user's behalf.

#### 2026-12-24 — planning M003/S01

- **Q:** After M002's review: should names have a maximum length? — **A:** 128
  characters, in the next slice, released as `v2.1.0`.
- **Q:** Should the limit also apply to documents marked `schemaVersion` 1? — **A:** Both
  versions.
- **Q:** Is the design approved: a lane, pattern, passage or meter level name over 128
  characters is refused as malformed, alone, where any other bad name is reported, as a
  fixed rule in the design document, the schema and both evaluators? — **A:** Approved.
- **Decision:** the slice is bounded, with its design in this file and the plan —
  **Why:** both readers and the schema already check every name in one place.
- **Decision:** no limit on how many problems `read` reports — **Why:** the design
  promises to report every reserved construct.
- **Decision:** no evaluator option — **Why:** two readers must not disagree about which
  documents are valid.

#### 2026-12-24 — executing M003/S01

- **Decision:** the test `Arrangement.LongNamesAreCounted` lengthens a passage's name
  after reading, where it used to read a long one — **Why:** `read` now refuses such a
  document, but the work limit it tests is still reached by a document built in code.
- **Decision:** a document built in code is not checked for the length of its names —
  **Why:** it is not checked for the form of a name either; the rule is about reading.
