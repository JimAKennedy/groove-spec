---
class: gated
---

# M002/S02 — plan: a spec has a meter

**Slice:** `M002/S02` in `docs/plans/language-v1/ledger.md`
**Design:** `M002-S02-design.md`, approved 2026-12-23

## Task status

- [x] Task 1 — A meter is read, evaluated and given, and accents can name its levels
- [ ] Task 2 — The README's meter, and the slice closed

## Definition of Done

- [ ] A meter declares its own pulse and an ordered list of levels, each a pattern
      expression in that pulse
- [ ] Each short form (`4/4`, `3/4`, `6/8` and an additive grouping such as
      `[2, 2, 3]`) expands to the levels the design gives it, each checked by a case
- [ ] A pulse's metric weight is the number of levels that contain it, and in 4/4
      beat 1 outweighs beat 3, which outweighs beats 2 and 4
- [ ] Declaring a meter changes no hit's accent: a case with a meter and no accent
      opt-in performs exactly as the same case without the meter
- [ ] A lane's accent can name meter levels, and a lane whose pulse differs from
      the meter's is weighed by each hit's time in whole notes
- [ ] A hit between the meter's pulses has the lowest weight
- [ ] The 7/8 passage counted 2+2+3 is a case, with its accents on the start of
      each group
- [ ] The two evaluators agree on every new case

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

## Task 1 — A meter is read, evaluated and given, and accents can name its levels

**Files:** `docs/language-design.md` (a new §3.6; §3.5, §4, §4.1, §4.2, §4.3, §10),
`schema/`, `src/read.cpp`, `src/evaluate.cpp`, `src/capabilities.cpp`,
`src/perform.cpp`, `src/check.h`, `include/groovespec/`, `python/groovespec/`,
`tools/run_conformance.py`, `tools/check_schema.py`, `conformance/`, `tests/`.
**Consumes:** `Play::accents` and `Evaluator::lane`, from S01.
**Produces:** `Meter` and `MeterLevel` in `document.h`; `Accent` holding a pattern or a
level's name; `Evaluator::inLanePulses`, which turns a level into onsets in a lane's
pulse; `Performance::meter`, with `weightAt`; an optional `meter` beside a case's `lanes`.
**Closes:** GS34, GS35, GS36, GS37.

1. Write the rules into the design, then the schemas.
2. Write the cases by hand from the design's "Checked by" list, and see the Python
   evaluator, then the C++ library, fail on them.
3. Reader: the three forms, each fault where the design puts it, and `{"meter": …}` as
   an accent or an item of a list, in version 2 only.
4. Evaluation: the meter before the plays; a short form expands to the levels the design
   gives; the bar rule; weights; a level in a lane's pulse, without overflow.
5. The Python evaluator, as said above. Add a case for each wrong reading it finds that
   passes every case.
6. Every token, evidence, commit.

## Task 2 — The README's meter, and the slice closed

**Files:** `README.md`, `conformance/`, `docs/plans/language-v1/`. **Closes:** GS38.

1. Add a section "Meter" with 4/4 accents on beats 1 and 3, and 7/8 as 2+2+3, each a
   case in both runners.
2. Every token, evidence, the definition of done ticked, the slice closed, commit.

## Coverage

| Definition of done | Task |
|---|---|
| Own pulse and levels; short forms; weights; no accent by itself; named levels; hits between pulses; 7/8; agreement | 1 |
| README and the 7/8 row | 2 |
