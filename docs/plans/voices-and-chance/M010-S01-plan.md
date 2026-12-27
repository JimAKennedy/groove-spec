---
class: gated
---

# M010/S01 — plan: pitch is chosen from a sieve

**Slice:** `M010/S01` in `docs/plans/voices-and-chance/ledger.md`
**Design:** `M010-design.md`, approved 2026-12-27

## Task status

- [x] Task 1 — Origins, `from`, `any` and `like`, in both evaluators
- [x] Task 2 — One line in two scales: the programs, the README, and the slice closed

## Definition of Done

- [x] The design settles, and the owner approves before code: how an origin is written, how a member of a sieve is numbered, and what a sieve with no member in range means
- [x] A law or a cycle chooses from the members of a pattern within the lane's range
- [x] Two ways of writing one sieve give the same notes
- [x] A sieve on 11, 13, 17, 19 and 23 can be chosen from, without listing its period
- [x] A law in a passage can draw as it would in another passage, so one line can be heard in two sieves
- [x] What is said of Xenakis's practice has been checked against a published source, or is not a case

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

## Task 1 — Origins, `from`, `any` and `like`, in both evaluators

**Closes:** VC25, VC26, VC28, VC39.
**Files:** `docs/language-design.md` (§3.9, §3.10, §4 to §4.3, §10), `schema/`, `conformance/`, `conformance/README.md`, `include/groovespec/`, `src/`, a new `src/sieve.h` and
`src/sieve.cpp`, `python/groovespec/`, `tools/run_conformance.py`, `tools/check_schema.py`, `tools/groovespec/json_writer.cpp`, `tools/groovespec/needs.cpp`, `tests/`.
**Consumes:** `Choice`, `Law`, `chance::key` and the capabilities of M009.
**Produces:** version 6 of both schemas; `Tuning::origin`; `Choice::from`, `Law::from`, `Law::any` and `Law::like`; `contains(pattern, table, n)`, which says whether a number is in a pattern without its
period; `PerformedLane::origin`; the capability `notes` with optional `units` and `range`; the refusal `pitch-origin`.

1. The rules into the language design, from `M010-design.md`, then the schemas, the case format and both runners. The `newer-version` cases move to version 7, and the run
   raises each case that performs to version 6.
2. `contains`, its tests first: over random patterns it agrees with the period listed, below 0 too, and it answers for the sieve on 11, 13, 17, 19 and 23. A wrong argument is refused as evaluation refuses it.
3. The cases, their expected values from a script that uses neither evaluator: origins and their two spellings; member numbers up, down and by position; `any` with and without `from`; two writings of one sieve; no member in range;
   a number the sieve lacks; the sieve on five primes; `like`; each refusal of the design's table for this slice. See the library fail on them.
4. The reader, the evaluation, the result and the capabilities. A `from` is evaluated in its statement's place, before the numbers that count in it.
5. The Python evaluator, by an isolated subagent. A case for each wrong reading that passes every case.
6. Every token, evidence, commit.

## Task 2 — One line in two scales: the programs, the README, and the slice closed

**Closes:** VC27.
**Files:** `tools/groovespec/`, `tools/compare_random.py`, `examples/specs/`, `examples/midi-engine/`, `README.md`, `docs/command.md`, `docs/library.md`, `docs/javascript.md`, `tests/`, plans.
**Consumes:** all that task 1 produces.

1. Tests, seen failing: `show` names the origin of a lane, and agrees with `hitAt` at every pulse of every case; `needs` asks for `notes`, and with less it is not enough.
2. The programs. Random specs with origins, `from`, `any` and `like`.
3. The milestone's demo as a case: one line in a sieve on 8 and 5, and `like` it in one on 11 and 13, with quarter tones.
4. The README's section on scales, its documents cases. The pages.
5. Every token, evidence, the definition of done ticked, the slice closed, commit.

## Coverage

| Definition of done | Task |
|---|---|
| The design settles, and the owner approves before code: how an origin is written, how a member of a sieve is numbered, and what a sieve with no member in range means | `M010-design.md` |
| A law or a cycle chooses from the members of a pattern within the lane's range | 1 |
| Two ways of writing one sieve give the same notes | 1 |
| A sieve on 11, 13, 17, 19 and 23 can be chosen from, without listing its period | 1 |
| A law in a passage can draw as it would in another passage, so one line can be heard in two sieves | 1 |
| What is said of Xenakis's practice has been checked against a published source, or is not a case | 1: no case or page makes the claim |
