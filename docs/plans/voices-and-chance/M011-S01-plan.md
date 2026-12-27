---
class: gated
---

# M011/S01 — plan: moduli change within a passage

**Slice:** `M011/S01` in `docs/plans/voices-and-chance/ledger.md`
**Design:** `M011-design.md`, approved 2026-12-27

## Task status

- [x] Task 1 — `moduli` and `then`, in both evaluators
- [ ] Task 2 — The engines, programs and pages show a lane that changes, and the slice closed

## Definition of Done

- [ ] The design settles, and the owner approves before code: how new moduli are given, and what becomes of a remainder the new modulus has no room for: dropped, wrapped or refused, as the document says
- [ ] A change of moduli keeps the formula, and never replaces it with its members
- [ ] The language design's open question on changing moduli is answered, with examples from published sources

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

Every task runs every token before its commit, those of the other slices included, since CI does. `conformance` and `random` build in one folder, so they run one after the other. The Python evaluator is
changed from the language design, the schemas and the cases alone, by a subagent that does not read `src/`, `include/`, `tests/` or `docs/plans/`.

## Task 1 — `moduli` and `then`, in both evaluators

**Closes:** VC32.
**Files:** `docs/language-design.md` (§3.1, §3.4, §3.5, §3.9, §3.10, §4 to §4.3, §10), `schema/`, `conformance/`, `conformance/README.md`, `include/groovespec/`, `src/`, `python/groovespec/`, `tools/run_conformance.py`, `tools/check_schema.py`,
`tools/groovespec/json_writer.cpp`, `tools/groovespec/needs.cpp`, `tests/`.
**Consumes:** `Evaluator::within`, `Choice::from`, `Law::from` and the capabilities, as M010 left them.
**Produces:** version 7 of both schemas; the pattern operator `Moduli`; `Then`, a bar and a pattern, on a `play`, a `pitch` choice and a law for `pitch`; `PerformedLane::then`, the times at which the lane changes, each with the whole lane as it is from there; the capability
`maxChanges` and its refusal `changes`.

1. The rules into the language design, from `M011-design.md`, with the published sources and the answer to the open question, then the schemas, the case format and both runners. The `newer-version` cases move to version 8, and the run raises
   each case that performs to version 7.
2. The cases, their expected values from a script that uses neither evaluator: two moduli exchanged; a change through a `ref`; a change within a change; a remainder wrapped, dropped, and landing on one already there; a `residue` left silent; a
   modulus that is not in the pattern; the change of *Psappha*, and the paper's own formula; `then` on a `play`, a `pitch` statement and a law; two of them on one lane at different bars; a construction, a shift, a break and a `loop` across a change; each refusal; engines that lack each. See the library fail on them.
3. The reader, the evaluation, the result and the capabilities. Laws over generated specs: each stretch of a lane is what the document gives with that pattern from the start.
4. The Python evaluator, by an isolated subagent. A case for each wrong reading that passes every case.
5. Every token, evidence, commit.

## Task 2 — The engines, programs and pages show a lane that changes, and the slice closed

**Closes:** no row of its own; it closes the slice.
**Files:** `tools/groovespec/`, `tools/compare_random.py`, `examples/midi-engine/`, `examples/specs/`, `web/`, `README.md`, `docs/command.md`, `docs/library.md`, `docs/javascript.md`, `tests/`, plans.

1. Tests, seen failing: `show` draws a lane as it is in each bar; the MIDI file and the JavaScript hits, over every case, have the hits of each stretch.
2. The programs, the example engine and the module. Random specs with `moduli` and `then`.
3. The README's section on a scale that turns, its documents cases. The pages.
4. Every token, evidence, the definition of done ticked, the slice closed, commit.


## Coverage

| Definition of done | Task |
|---|---|
| The design settles, and the owner approves before code: how new moduli are given, and what becomes of a remainder the new modulus has no room for: dropped, wrapped or refused, as the document says | 1, from the approved design |
| A change of moduli keeps the formula, and never replaces it with its members | 1 |
| The language design's open question on changing moduli is answered, with examples from published sources | 1 |
