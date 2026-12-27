---
class: gated
---

# M011/S02 — plan: density moves, and is laid out as a grid

**Slice:** `M011/S02` in `docs/plans/voices-and-chance/ledger.md`
**Design:** `M011-design.md`, approved 2026-12-27

## Task status

- [ ] Task 1 — A chance that moves, and the grid, in both evaluators
- [ ] Task 2 — The engines, programs and pages show both
- [ ] Task 3 — A reader, the owner hears a piece, and the slice closed

## Definition of Done

- [ ] The chance of a hit can move from one value to another over a span of bars
- [ ] A piece can be written as densities by lane and section, and each cell is a law that can be read back
- [ ] The owner has heard a piece made this way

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

Every task runs every token before its commit, those of the other slices included, since CI does. `conformance` and `random` build in one folder, so they run one after the other. The Python evaluator is
changed from the language design, the schemas and the cases alone, by a subagent that does not read `src/`, `include/`, `tests/` or `docs/plans/`.

## Task 1 — A chance that moves, and the grid, in both evaluators

**Closes:** VC33, VC34.
**Files:** as task 1 of S01.
**Consumes:** `Law` and `PlacedPassage`, and the lanes that change of S01.
**Produces:** `Law::to` and `Law::span`; `Document::grid`; `PerformedLaw` with a chance at each pulse; `PlacedPassage::laws`, those that the grid sets in an entry; the capabilities and refusals `moving-keep` and `grid`.

1. The rules into the language design, with exact arithmetic for the chance at a pulse, then the schemas.
2. The cases, as in S01: a chance that rises, falls and stays; before and after its span; with `in`, `loop`, `again`, `like`, a shift and a lane that changes; a grid with each form of cell; a passage that plays twice in two cells; each refusal; engines that lack each. See the library fail on them.
3. The reader, the evaluation, the result and the capabilities. Laws over generated specs: a rising chance loses no hit; each cell gives the hits of the law written into a passage.
4. The Python evaluator, by an isolated subagent. A case for each wrong reading that passes every case.
5. Every token, evidence, commit.

## Task 2 — The engines, programs and pages show both

**Closes:** no row of its own.
**Files:** as task 2 of S01.

1. Tests, seen failing: `show` prints the grid and what each section plays; the MIDI file and the JavaScript hits, over every case, follow the grid and a chance that moves.
2. The programs, the example engine and the module. Random specs with both.
3. The README's section on density, its documents cases. The pages.
4. Every token, evidence, commit.

## Task 3 — A reader, the owner hears a piece, and the slice closed

**Closes:** no row of its own; it closes the slice.
**Files:** `examples/pieces/`, the pages, plans.

1. A piece made from a grid over a sieve whose moduli change on the way, in `examples/pieces/`.
2. A reader who has not seen the repository writes a piece from the README alone. Mend what stops them.
3. **Planned pause.** The owner hears the piece. What they ask for is done, or halts the run where it would widen the slice.
4. Every token, evidence, the definition of done ticked, the slice closed, commit.


## Coverage

| Definition of done | Task |
|---|---|
| The chance of a hit can move from one value to another over a span of bars | 1 |
| A piece can be written as densities by lane and section, and each cell is a law that can be read back | 1 |
| The owner has heard a piece made this way | 3 |
