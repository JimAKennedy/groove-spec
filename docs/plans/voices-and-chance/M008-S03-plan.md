---
class: gated
---

# M008/S03 — plan: a drum can be tuned

**Slice:** `M008/S03` in `docs/plans/voices-and-chance/ledger.md`
**Design:** `M008-design.md`, approved 2026-12-25

## Task status

- [x] Task 1 — A lane is tuned by steps, in both evaluators
- [x] Task 2 — The command and the README show a tuned drum, and the slice closed

## Definition of Done

- [x] A lane can declare steps around its own sound, and each hit takes one as it takes a voice, with 0 where nothing chooses
- [x] A step outside the declared range is refused at its place
- [x] An engine declares which steps and what range it can tune, and refuses the rest by name
- [x] A lane may have both voices and steps, and the README shows a tuned drum with no note or key in it

## Validation

| Token | Command |
|---|---|
| `format` | `pre-commit run --all-files` |
| `doc-discipline` | `GITHUB_BASE_REF=main, then cmake -S examples/midi-engine -B build-docs -DCMAKE_BUILD_TYPE=Release -DGROOVESPEC_BUILD_TOOLS=ON && cmake --build build-docs --parallel && jk-standards all && python3 tools/check_documented.py` |
| `unit` | `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build --parallel && ctest --test-dir build --output-on-failure` |
| `asan` | `cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DGROOVESPEC_SANITIZER=asan && cmake --build build-asan --parallel && ctest --test-dir build-asan --output-on-failure` |
| `gcc` | `cmake -S . -B build-gcc -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER="${GCC_CXX:-g++-16}" && cmake --build build-gcc --parallel && ctest --test-dir build-gcc --output-on-failure` |
| `fixtures` | `python3 tools/make_fixtures.py --check` |
| `schema` | `python3 tools/check_schema.py` |
| `conformance` | `python3 tools/run_conformance.py && cmake -S . -B build-command -DCMAKE_BUILD_TYPE=Release -DGROOVESPEC_BUILD_TESTS=OFF && cmake --build build-command --parallel && python3 tools/compare_command.py build-command/tools/groovespec/groovespec` |
| `random` | `cmake -S . -B build-command -DCMAKE_BUILD_TYPE=Release -DGROOVESPEC_BUILD_TESTS=OFF && cmake --build build-command --parallel && python3 tools/compare_random.py build-command/tools/groovespec/groovespec` |

Python tokens run with `.venv` active. Every task runs every token before its commit, and `wasm`, `guide` and `examples` too, since CI
does. A commit carries `Plan:`, `Slice:` and `Rows:` trailers, with `Rows:` left out when it closes none, and
`Docs-Not-Affected: <doc>: <reason>` for each mapped document it leaves alone.

The Python evaluator is changed from the language design, the schemas and the cases alone, by a subagent that does not read
`src/`, `include/`, `tests/` or `docs/plans/`.

## Task 1 — A lane is tuned by steps, in both evaluators

**Closes:** VC12, VC13.
**Files:** as S02 task 1.
**Consumes:** `Choice`, `Hits::voices`, `hitAt` and the order of checks, from S02.
**Produces:** `Tuning {unit, low, high}` and `Lane::tuning`; `Hits::steps`, empty when nothing chooses; `PerformedLane::unit`; `step` in
`Sounding` and `TimedHit`; `Capabilities::pitch`, with `units` and a range; the refusals `pitch`, `pitch-unit` and `pitch-range`;
`pitchUnit` and `pitch` as members of a case's lane.

1. The rules into the design, §3.8 and the others, then the schemas, the case format and both runners. A unit is `p/q octave`, one space
   between, `p/q` as a pulse is and reduced alike.
2. The cases of the design's "Checked by" that have steps, and lanes with both, their expected values from a script that uses neither
   evaluator. See the library fail on them.
3. Reader, evaluation and capabilities. A lane with both choices has the period of both. Of `pitch-unit` and `pitch-range`, the
   unit is first, and both are given.
4. The Python evaluator, by the same isolated subagent. Add a case for each wrong reading that passes every case.
5. Every token, evidence, commit.

## Task 2 — The command and the README show a tuned drum, and the slice closed

**Files:** as S02 task 2.

1. Tests, seen failing, as S02 task 2 for steps: the row of steps agrees with `hitAt`, and `needs` asks for the unit and the range.
2. `show`: a row of steps under a lane that has them, each signed, and `0` where it is the drum's own sound. Where a step takes more columns than there
   are, the row is a list of the steps instead.
3. `compare_random.py` makes specs with steps.
4. The README's tuned drum, its document a case, with no note or key in it.
5. Every token, evidence, the definition of done ticked, the slice closed, commit.

## Coverage

| Definition of done | Task |
|---|---|
| Steps, and 0 where nothing chooses; a step out of range; what an engine declares; both on one lane | 1 |
| README | 2 |
