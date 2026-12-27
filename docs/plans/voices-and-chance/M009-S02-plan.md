---
class: gated
---

# M009/S02 — plan: sounds are drawn by weight

**Slice:** `M009/S02` in `docs/plans/voices-and-chance/ledger.md`
**Design:** `M009-design.md`, approved 2026-12-26

## Task status

- [ ] Task 1 — Voices and steps are drawn by weight, in both evaluators
- [ ] Task 2 — The programs play drawn sounds, and the slice closed

## Definition of Done

- [ ] A law draws each hit's voice or step by whole-number weights
- [ ] Drawing a voice changes no hit, and adding a law to one lane changes no draw of another
- [ ] Over many seeds the voices follow their weights, within a stated bound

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
| `examples` | `cmake -S examples/midi-engine -B build-examples -DCMAKE_BUILD_TYPE=Debug && cmake --build build-examples --parallel && ctest --test-dir build-examples --output-on-failure --no-tests=error` |
| `random` | `cmake -S . -B build-command -DCMAKE_BUILD_TYPE=Release -DGROOVESPEC_BUILD_TESTS=OFF && cmake --build build-command --parallel && python3 tools/compare_random.py build-command/tools/groovespec/groovespec` |

Python tokens run with `.venv` active. `conformance` and `random` build in one folder, so they run one after the other. Every task runs every token before its commit, and `wasm` and
`guide` too, since CI does. A commit carries `Plan:`, `Slice:` and `Rows:` trailers, with `Rows:` left out when it closes none, and `Docs-Not-Affected: <doc>: <reason>` for each mapped
document it leaves alone.

The Python evaluator is changed from the language design, the schemas and the cases alone, by a subagent that does not read
`src/`, `include/`, `tests/` or `docs/plans/`.

## Task 1 — Voices and steps are drawn by weight, in both evaluators

**Closes:** VC21.
**Files:** `docs/language-design.md`, `schema/`, `conformance/`, `include/groovespec/`, `src/`, `python/groovespec/`, `tools/run_conformance.py`,
`tools/groovespec/json_writer.cpp`, `tests/`.
**Consumes:** the generator, `Law` and `PerformedLane::laws` of S01.
**Produces:** a `Law` with weights; a voice and a step in `Sounding` and `TimedHit` that a law draws.

1. The rules into the language design, the schemas and the case format.
2. The cases of the design's "Checked by" that have weights, from a script that uses neither evaluator: a weight of 0, weights written in another order, steps from the lowest up,
   and each refusal. See the library fail on them.
3. The reader, evaluation, `hitAt` and `hitsOf`. The capabilities `voices`, `pitch`, `pitch-unit` and `pitch-range` are asked of a law as of a statement.
4. Laws over generated patterns: drawing a voice changes no hit; a law on one lane changes no draw of another. Over many fixed seeds each voice and step is within five standard
   deviations of its weight.
5. The Python evaluator, by an isolated subagent. A case for each wrong reading that passes every case.
6. Every token, evidence, commit.

## Task 2 — The programs play drawn sounds, and the slice closed

**Closes:** nothing more.
**Files:** `tools/groovespec/`, `tools/compare_random.py`, `examples/midi-engine/`, `docs/command.md`, `docs/library.md`, `tests/`, `docs/plans/voices-and-chance/`.

1. Tests, seen failing: `show` has the row of voices or steps for a lane that draws them; `needs` asks for what the law needs; `midi-engine` gives each drawn voice its note and each
   drawn step its pitch.
2. The programs, and random specs with weights.
3. The pages. Every token, evidence, the definition of done ticked, the slice closed, commit.

## Coverage

| Definition of done | Task |
|---|---|
| Weights; nothing else changed; many seeds | 1 |
