---
class: gated
---

# M004/S02 — plan: a pattern builds up and thins out

**Slice:** `M004/S02` in `docs/plans/language-v1/ledger.md`
**Design:** `M004-S02-design.md`, approved 2026-12-24

## Task status

- [ ] Task 1 — A lane builds up and thins out, in both evaluators
- [ ] Task 2 — The README's build, and the slice closed

## Definition of Done

- [ ] The design settles, and the user approves before code: the order in which hits
      arrive and leave, how they are spread over the span, and what the lane plays before
      and after it
- [ ] A construction goes from no hits to the lane's whole pattern over its span, and
      never plays a hit the pattern does not have
- [ ] A reduction over the same span is defined by the same order, and the relation
      between the two is a named test
- [ ] The state at any bar is computed without playing the bars before it
- [ ] A span with fewer bars than hits, one with more, and a pattern with no hits are
      each a case
- [ ] A hit keeps the accent level the whole pattern gives it
- [ ] The result stays small however long the span is, or the evaluator refuses it by
      its own limit
- [ ] The two evaluators agree on every new case, and the README shows a pattern building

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

## Task 1 — A lane builds up and thins out, in both evaluators

**Files:** `docs/language-design.md` (§3.4, §4, §4.1, §4.2, §4.3), `schema/`,
`conformance/README.md`, `src/read.cpp`, `src/capabilities.cpp`, `src/perform.cpp`,
`src/check.h`, `include/groovespec/document.h`, `include/groovespec/perform.h`,
`include/groovespec/capabilities.h`, `python/groovespec/`, `tools/`, `conformance/`,
`tests/`.
**Consumes:** `Process`, `PerformedLane`, `sounds`, `hitsOf` and `Capabilities::processes`,
from S01.
**Produces:** `Process::Type::Construction` and `Reduction`, with `from` and `to` in bars;
`Change` and `PerformedLane::changes`; `reduce(const PerformedLane&)`, the lane over the
shortest period after which its hits, their levels and their times of change all repeat;
`changes` as a member of a case's lane.
**Closes:** GS54, GS55, GS56.

1. Write the rules into the design, then the schemas, the case format and both runners.
   A `span` is read as an operator's array is: not an array of two is the fault at `span`,
   then each item in order, then their order at `span`. Then no meter in force, at `span`.
   Then an overlap with an earlier process of either type on the lane, at the statement.
2. Write the cases from the design's "Checked by" list, their expected values from a
   script that uses neither evaluator, and see the library fail on them.
3. Reader, evaluation, `sounds` and `hitsOf`. Each hit's bar without overflow for any span,
   times refused as a break's are, and the work of each list of times counted by its size.
4. The mirror as a law over generated patterns, in `tests/laws_test.cpp`.
5. Capabilities: both types; a refusal gives the lane; the period checked is that of
   `reduce(const PerformedLane&)`, so that an engine is not asked to bring in one at a time
   hits it holds as one.
6. The Python evaluator, by the same isolated subagent as S01's. Add a case for each wrong
   reading it finds that passes every case.
7. Every token, evidence, commit.

## Task 2 — The README's build, and the slice closed

**Files:** `README.md`, `docs/plans/language-v1/`. **Closes:** GS57.

1. Add a section "Build" whose document is a case in both runners.
2. Every token, evidence, the definition of done ticked, the slice closed, commit.

## Coverage

| Definition of done | Task |
|---|---|
| Design approved; from none to all; the mirror; any bar on its own; short and long spans and no hits; accent levels; a small result | 1 |
| README, and agreement on every case | 1 and 2 |
