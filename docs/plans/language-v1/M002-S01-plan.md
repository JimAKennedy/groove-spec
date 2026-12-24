---
class: gated
---

# M002/S01 — plan: accents have levels

**Slice:** `M002/S01` in `docs/plans/language-v1/ledger.md`
**Design:** `M002-S01-design.md`, approved 2026-12-23

## Task status

- [x] Task 1 — A result can carry each hit's accent level
- [x] Task 2 — Version 2, accent lists, and an engine's accent levels
- [x] Task 3 — The README's major and minor accents, and the slice closed

## Definition of Done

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

## Validation

| Token | Command |
|---|---|
| `format` | `pre-commit run --all-files` |
| `doc-discipline` | `GITHUB_BASE_REF=main jk-standards all` |
| `unit` | `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build --parallel && ctest --test-dir build --output-on-failure` |
| `asan` | `cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DGROOVESPEC_SANITIZER=asan && cmake --build build-asan --parallel && ctest --test-dir build-asan --output-on-failure` |
| `fixtures` | `python3 tools/make_fixtures.py --check` |
| `schema` | `python3 tools/check_schema.py` |
| `conformance` | `python3 tools/run_conformance.py` |

Python tokens run with `.venv` active. Every task runs every token before its commit.
A commit carries `Plan:`, `Slice:` and `Rows:` trailers, with `Rows:` left out when it
closes none. A change under `src/`, `include/` or `schema/` changes the language design
in the same commit, or carries `Docs-Not-Affected: <reason>`.

The Python evaluator is changed from the language design, the schemas and the cases
alone, by a subagent that does not read `src/`, `include/`, `tests/` or `docs/plans/`.

## Task 1 — A result can carry each hit's accent level

**Files:** `include/groovespec/evaluate.h`, `src/evaluate.cpp`,
`tests/accent_test.cpp`, `tests/perform_test.cpp`, `tests/conformance_test.cpp`,
`tools/run_conformance.py`, `schema/case.schema.json`, `conformance/README.md`.
**Produces:** `Hits::levels`, a `std::vector<std::int32_t>` parallel to
`onsets.pulses`, 0 for unaccented, which replaces `Hits::accented`; both runners
compare an optional `levels`.

1. Change the tests that read `accented` to expect `levels`, and add
   `ReduceHits.LevelsMustRepeat`: hits at 0 and 2 of 4 with levels 1 and 2 keep period
   4. Build and see it fail to compile.
2. Replace the field. `Evaluator::lane` takes a list of accents, each an `Onsets`, and
   gives each hit the position of the first that holds it. `reduce` compares levels.
3. Runners: `levels` missing from a case means 1 for each accented hit. Schema: an
   optional `levels` of integers of at least 1. Prove the comparison can fail by
   changing one level in a scratch copy of a case.
4. Every token; evidence; commit. `Docs-Not-Affected`, since no rule changes.

## Task 2 — Version 2, accent lists, and an engine's accent levels

**Files:** `docs/language-design.md` (§3.5, §4, §4.1, §4.2, §4.3),
`schema/groove-spec.schema.json`, `schema/capabilities.schema.json`,
`schema/case.schema.json`, `src/read.cpp`, `src/capabilities.cpp`, `src/perform.cpp`,
`src/check.h`, `include/groovespec/document.h`, `include/groovespec/capabilities.h`,
`python/groovespec/`, `conformance/`, `tests/`.
**Consumes:** `Hits::levels`. **Produces:** `Play::accents`, a list of
`Accent{pattern, at}` with `accentIsList`; `Capabilities::accentLevels`.
**Closes:** GS28, GS29, GS30, GS31.

1. Write the rules into the design, then the schemas.
2. Write the cases by hand from the design's "Checked by" list, move the two
   `newer-version` cases and `tests/documents/unsupported/newer-version.json` to
   version 3, and see both runners fail on the new cases.
3. Reader: `schemaVersion` 1 and 2; an accent list only in 2; empty is malformed.
   Evaluation refuses at the entry. Capabilities: version 2 and `accentLevels`.
4. The Python evaluator, as said above.
5. Every token, and every version 1 case file unchanged by `git diff` but the two
   named; evidence; commit.

## Task 3 — The README's major and minor accents, and the slice closed

**Files:** `README.md`, `docs/plans/language-v1/`.
**Closes:** GS32.

1. Add a section "Major and minor accents" with a version 2 document and its result,
   named by the next free `readme-<n>`; see it run as a case in both runners.
2. Every token; evidence; tick the definition of done; close the slice; commit.

## Coverage

| Definition of done | Task |
|---|---|
| Ordered list; one pattern is a list of one; version 1 cases unchanged; levels declared and refused; evaluators agree | 2 |
| A performance gives each level | 1, 2 |
| README | 3 |
