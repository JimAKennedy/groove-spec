---
class: gated
---

# M004/S03 — plan: one lane moves against another

**Slice:** `M004/S03` in `docs/plans/language-v1/ledger.md`
**Design:** `M004-S03-design.md`, approved 2026-12-24

## Task status

- [x] Task 1 — A lane moves, and processes combine, in both evaluators
- [ ] Task 2 — The README's shift, and the slice closed

## Definition of Done

- [ ] The design settles, and the user approves before code: whether the shift is made in
      whole pulses at stated moments, its direction, and whether accents move with the
      hits
- [ ] A shift arrives at its stated offset at the end of its span and holds it, and from
      there the lane equals its pattern under `rotate`
- [ ] A shift of 0, one of a whole period, and a negative one are each a case
- [ ] A lane with a shift, a break and a construction has one result, by S01's order,
      and it is a case
- [ ] The milestone's demo is a case
- [ ] The two evaluators agree on every new case, and the README shows a lane shifting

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

## Task 1 — A lane moves, and processes combine, in both evaluators

**Files:** `docs/language-design.md` (§3.4, §4, §4.1, §4.2, §4.3), `schema/`,
`conformance/README.md`, `src/read.cpp`, `src/capabilities.cpp`, `src/perform.cpp`,
`src/check.h`, `include/groovespec/document.h`, `include/groovespec/perform.h`,
`python/groovespec/`, `tools/`, `conformance/`, `tests/`.
**Consumes:** `Process` with `from` and `to`, `Change`, `sounds`, `hitsOf`, and the reading
of `lane` and `span`, from S01 and S02.
**Produces:** `Process::Type::PhaseShiftLock` with `offset`; `Shift` and
`PerformedLane::shifts`; `heard(lane, pulse)`, the accent level at which a pulse sounds, or
nothing; `shifts` as a member of a case's lane, and `levels` as one of its `sounds`.
**Closes:** GS58, GS59.

1. Write the rules into the design, then the schemas, the case format and both runners.
   `offset` is read as `lane` and `span` are, in the order written. The spans of shifts are
   compared with those of shifts alone.
2. Write the cases from the design's "Checked by" list, the combined case and the
   milestone's demo among them, their expected values from a script that uses neither
   evaluator, and see the library fail on them.
3. Reader and evaluation. The moments counted as work before they are made, and every
   step free of overflow for any two offsets and any span.
4. `heard`, `sounds` and `hitsOf`, the last without visiting a pulse that is not a hit.
5. Arrival equal to `rotate`, accents and all, as a law over generated patterns, in
   `tests/laws_test.cpp`.
6. The Python evaluator, by the same isolated subagent as S01's. Add a case for each wrong
   reading it finds that passes every case.
7. Every token, evidence, commit.

## Task 2 — The README's shift, and the slice closed

**Files:** `README.md`, `docs/plans/language-v1/`. **Closes:** GS60.

1. Add a section "Shift" whose document is a case in both runners.
2. Every token, evidence, the definition of done ticked, the slice closed, commit.

## Coverage

| Definition of done | Task |
|---|---|
| Design approved; arrival, holding and `rotate`; shifts of 0, a period and backwards; one result for three processes; the demo | 1 |
| README, and agreement on every case | 1 and 2 |
