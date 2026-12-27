---
class: gated
---

# M010/S02 — plan: notes have length and loudness

**Slice:** `M010/S02` in `docs/plans/voices-and-chance/ledger.md`
**Design:** `M010-design.md`, approved 2026-12-27

## Task status

- [ ] Task 1 — Lengths and dynamics, in both evaluators
- [ ] Task 2 — The programs and pages show both, and the slice closed

## Definition of Done

- [ ] A lane can give its notes lengths, and one that does not is unchanged
- [ ] A lane can declare a range of loudness and choose from it, and the design says how that stands beside accents
- [ ] An engine declares both, and refuses what it lacks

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

## Task 1 — Lengths and dynamics, in both evaluators

**Closes:** VC29, VC30.
**Files:** as task 1 of S01.
**Consumes:** `Choice`, `Law` and the capabilities as S01 left them.
**Produces:** `Lane::lengths` and `Lane::dynamics`; `Choice::Of` and `Law::Kind` with `Length` and `Dynamic`; `PerformedLane::lengths` and `dynamics`, and `Hits` with what each hit takes; `Sounding` and `TimedHit`
with both; the capabilities and refusals `lengths` and `dynamics`.

1. The rules into the language design, a new section after §3.9, with the lane as one line and what an accent is beside a dynamic. Then the schemas.
2. The cases, as in S01: the ordinary one; `cycle`, `where` and laws; a lane with voices, steps, lengths and dynamics at once; each refusal; engines that lack each. See the library fail on them.
3. The reader, the evaluation, the result and the capabilities. Laws over generated specs: declaring or choosing either changes no hit, voice, step or accent.
4. The Python evaluator, by an isolated subagent. A case for each wrong reading that passes every case.
5. Every token, evidence, commit.

## Task 2 — The programs and pages show both, and the slice closed

**Closes:** no row of its own; it closes the slice.
**Files:** `tools/groovespec/`, `tools/compare_random.py`, `examples/specs/`, `README.md`, `docs/command.md`, `docs/library.md`, `tests/`, plans.

1. Tests, seen failing: `show` gives the length and the dynamic of each hit of a lane that has them, and shows any other lane as before.
2. The programs. Random specs with both.
3. The README's section on length and loudness, its documents cases. The pages.
4. Every token, evidence, the definition of done ticked, the slice closed, commit.

## Coverage

| Definition of done | Task |
|---|---|
| A lane can give its notes lengths, and one that does not is unchanged | 1 |
| A lane can declare a range of loudness and choose from it, and the design says how that stands beside accents | 1 |
| An engine declares both, and refuses what it lacks | 1 |
