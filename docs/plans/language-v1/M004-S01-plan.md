---
class: gated
---

# M004/S01 — plan: lanes break off

**Slice:** `M004/S01` in `docs/plans/language-v1/ledger.md`
**Design:** `M004-S01-design.md`, approved 2026-12-24

## Task status

- [x] Task 1 — A break is read, evaluated, performed and checked, under version 3
- [x] Task 2 — The README's break, and the slice closed

## Definition of Done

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

## Validation

| Token | Command |
|---|---|
| `format` | `pre-commit run --all-files` |
| `doc-discipline` | `GITHUB_BASE_REF=main jk-standards all` |
| `unit` | `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build --parallel && ctest --test-dir build --output-on-failure` |
| `asan` | `cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DGROOVESPEC_SANITIZER=asan && cmake --build build-asan --parallel && ctest --test-dir build-asan --output-on-failure` |
| `gcc` | `cmake -S . -B build-gcc -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER="${GCC_CXX:-g++-16}" && cmake --build build-gcc --parallel && ctest --test-dir build-gcc --output-on-failure` |
| `fixtures` | `python3 tools/make_fixtures.py --check` |
| `schema` | `python3 tools/check_schema.py` |
| `conformance` | `python3 tools/run_conformance.py` |

Python tokens run with `.venv` active. Every task runs every token before its commit.
A commit carries `Plan:`, `Slice:` and `Rows:` trailers, with `Rows:` left out when it
closes none. A change under `src/`, `include/` or `schema/` changes the language design
in the same commit, or carries `Docs-Not-Affected: <reason>`.

The Python evaluator is changed from the language design, the schemas and the cases
alone, by a subagent that does not read `src/`, `include/`, `tests/` or `docs/plans/`.

## Task 1 — A break is read, evaluated, performed and checked, under version 3

**Files:** `docs/language-design.md` (§3.4 rewritten; §4, §4.1, §4.2, §4.3), `schema/`,
`conformance/README.md`, `src/read.cpp`, `src/capabilities.cpp`, `src/perform.cpp`,
`src/check.h`, `include/groovespec/document.h`, `include/groovespec/perform.h`,
`include/groovespec/capabilities.h`, `python/groovespec/`, `tools/run_conformance.py`,
`tools/check_schema.py`, `conformance/`, `tests/`.
**Consumes:** `Passage`, `Entry`, `EvaluatedMeter`, `Time` and `hitsOf`, from M002.
**Produces:** `Process` in `document.h`, with `Document::processes` and
`Passage::processes`; `Break` and `PerformedLane::breaks` in `perform.h`;
`sounds(lane, pulse)`, which says whether a pulse of a lane is heard, in both evaluators;
`Capabilities::processes`; `breaks` and `sounds` as members of a case's lane.
**Closes:** GS49, GS50, GS51, GS52.

1. Write the rules into the design, then the schemas, the case format and both runners.
   The order in which the parts of a `process` are checked: it is an object; `type` is
   there, then is a type version 3 names; a type not built is reported as unsupported at
   the `process` value and read no further; its keys; the keys it lacks; its values in the
   order written; `bars` with no meter in force, at `every`; `length` against `every`.
2. Write the cases by hand from the design's "Checked by" list, and see both evaluators
   fail on them. Recompute the expected pulses by a script that uses neither.
3. Move `newer-version` and `newer-version-before-stray-key`, and any test that expects
   version 3 to be refused, to version 4. Change no other existing case.
4. Reader: version 3, and `process` in a document's or a passage's statements.
5. Evaluation: a break's `every` and `length` in whole notes, and its edges against each
   lane's pulses in whole numbers, refused as `period-too-long` with `needs` 0 where 64
   bits do not hold them. Count the work of each lane a break names.
6. `sounds`, without allocating, and `hitsOf` leaving out what does not sound.
7. Capabilities: `capabilitiesVersion` 3 with `processes`, and refusals of plays and
   processes together in statement order.
8. The Python evaluator, as said above. Add a case for each wrong reading it finds that
   passes every case.
9. Every token, evidence, commit.

## Task 2 — The README's break, and the slice closed

**Files:** `README.md`, `docs/plans/language-v1/`. **Closes:** GS53.

1. Add a section "Break" whose document is a case in both runners.
2. Every token, evidence, the definition of done ticked, the slice closed, commit.

## Coverage

| Definition of done | Task |
|---|---|
| Design approved; §3.4; silent lengths; other lanes unchanged; edges and lengths; earlier versions; types not built; declared by engines | 1 |
| README, and agreement on every case | 1 and 2 |
