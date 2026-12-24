---
class: gated
---

# M002/S03 — plan: a groove is an arrangement of passages

**Slice:** `M002/S03` in `docs/plans/language-v1/ledger.md`
**Design:** `M002-S03-design.md`, approved 2026-12-23

## Task status

- [x] Task 1 — Passages and an arrangement are read, evaluated, placed in time and checked
- [ ] Task 2 — The README's arrangement, and the slice closed

## Definition of Done

- [ ] The design settles the vision's five open questions (lengths in pulses,
      repeats, local pattern names, a different pulse per passage, and the
      reserved `section` statement), and the user approves it before code
- [ ] An arrangement names passages in order with lengths, and a passage named
      twice plays its one definition twice
- [ ] Each passage counts pulses from its own start, so its first pulse is its own
      pulse 0
- [ ] A lane a passage does not play has no hits in it
- [ ] A passage whose length is not a whole number of some playing lane's pulses is
      refused, naming the passage and the lane
- [ ] A performance with an arrangement is finite, and gives each passage's start
      and each hit's time and accent level
- [ ] A document with no arrangement performs as M001 defines it
- [ ] An engine declares whether it performs arrangements, and one that does not is
      told so by name
- [ ] The A 8 / B 12 / A 4 arrangement is a case, with passages starting at pulses
      0, 128 and 320
- [ ] The two evaluators agree on every new case, and the README takes a reader
      from one passage to an arrangement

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

## Task 1 — Passages and an arrangement are read, evaluated, placed in time and checked

**Files:** `docs/language-design.md` (a new §3.7; §4, §4.1, §4.2, §4.3), `schema/`,
`conformance/README.md`, `src/read.cpp`, `src/evaluate.cpp`, `src/capabilities.cpp`,
`src/perform.cpp`, `src/check.h`, `include/groovespec/`, `python/groovespec/`,
`tools/run_conformance.py`, `tools/check_schema.py`, `conformance/`, `tests/`.
**Consumes:** `Meter`, `EvaluatedMeter` and the separate evaluation of a meter and of
the plays under it, from S02.
**Produces:** `Passage` and `Entry` in `document.h`; `Performance::passages` and
`Performance::arrangement`; `hitsOf`, which gives the time and level of each hit of one
lane in one entry; the refusal kind `passage-length`; `Capabilities::arrangement`;
`passages` with `arrangement` as a third thing a case may expect.
**Closes:** GS39, GS40, GS41, GS42, GS43, GS46.

1. Write the rules into the design, then the schemas, the case format and both runners.
2. Write the cases by hand from the design's "Checked by" list, and see the Python
   evaluator and the C++ library fail on them. Recompute the expected starts, lengths
   and refusals by a script that uses neither.
3. Reader: the two shapes of a document, passages, entries, each fault in its place.
4. Evaluation: the document's meter once, each passage under its own meter or that one,
   the rest of the named patterns, then the entries' lengths. No memory beyond what the
   work limit counts, however many passages share a meter.
5. Times as exact fractions of a whole note, refused where 64 bits do not hold them.
6. Capabilities: `arrangement`, and `passage` in the refusals.
7. The Python evaluator, as said above. Add a case for each wrong reading it finds that
   passes every case.
8. Every token, evidence, commit.

## Task 2 — The README's arrangement, and the slice closed

**Files:** `README.md`, `conformance/`, `docs/plans/language-v1/`. **Closes:** GS44.

1. Add a section "Arrangement" that goes from one passage to A 8, B 12, A 4, a case in
   both runners.
2. Every token, evidence, the definition of done ticked, the slice closed, commit.

## Coverage

| Definition of done | Task |
|---|---|
| The five questions; passages reused; own pulse 0; silent lanes; lengths refused; finite, with times; no arrangement unchanged; declared by engines; the demo case | 1 |
| README, and agreement on every case | 2 |
