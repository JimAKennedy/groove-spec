---
class: gated
---

# M003/S01 — plan: names have at most 128 characters

**Slice:** `M003/S01` in `docs/plans/language-v1/ledger.md`
**Design:** bounded; approved 2026-12-24, recorded in `M003-decisions.md`

## Task status

- [x] Task 1 — A name over 128 characters is malformed

## Definition of Done

- [x] The design states the limit, the names it covers (lane, pattern, passage and
      meter level) and the `schemaVersion`s it applies to
- [x] A name of 128 characters is read and one of 129 is refused as malformed, for
      each kind of name, where it is declared and where it is referred to
- [x] The schema and both evaluators agree on every new case
- [x] Every existing conformance case passes unchanged
- [x] The document from M002's report is refused, and its peak memory, before and
      after, is in the evidence, with that of the same document using a name of 128
      characters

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

## Task 1 — A name over 128 characters is malformed

One task, because the rule and the memory it saves are one change.

**Files:** `docs/language-design.md` (§4.2), `schema/groove-spec.schema.json`,
`src/expression.cpp`, `src/expression.h`, `python/groovespec/reading.py`,
`conformance/`, `tests/malformed_test.cpp`, `docs/plans/language-v1/`.
**Consumes:** `isName` in `src/expression.cpp`, which every name in a document passes
through, and `$defs/name` in the schema. **Produces:** nothing a later task needs.
**Closes:** GS47, GS48.

1. Before any change, write the document of M002's report (version 1; one pattern name
   of 60,000 characters; 10,000 uses of `archetype` under it) and record the peak memory
   of `read` on it, built for release, and on the same document with a name of 128.
2. Write the rule into §4.2: the form of a name, the table of malformed rules, and that
   it holds in every `schemaVersion`.
3. Write the cases by hand. Names of 128, all accepted: `name-128-characters` (version
   2: a lane, a pattern, a passage and a level, each declared and referred to) and
   `name-128-characters-version-1` (a lane and a pattern). Names of 129, each refused
   at its own place: `malformed-name-129-lane`, `-lane-version-1`, `-pattern`,
   `-pattern-version-1`, `-passage`, `-level`, `-ref` and `-accent-level`. A `play`, an
   `of` and an entry may only repeat a declared name, so a long one there is already
   refused as undeclared: `malformed-name-129-play`, `-of` and `-entry`.
4. Add the test `Malformed.LongNameIsOneProblem`: the report's document is refused with
   one malformed problem, at the pattern's value.
5. See both runners and the test fail for want of the rule, except the three undeclared
   cases and the two of 128, which must pass already.
6. `isName` refuses more than 128 characters; `$defs/name` gains `maxLength` 128. The
   Python evaluator is changed by a subagent that reads the design, the schemas and the
   cases, not `src/`, `include/`, `tests/` or `docs/plans/`.
7. Show the cases catch a limit of 127, a limit of 129, and the limit missing from one
   kind of name at a time.
8. Measure step 1's documents again. Every token; evidence; close the slice; commit.
