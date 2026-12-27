---
class: gated
---

# M010/S03 — plan: the example engine plays pitches

**Slice:** `M010/S03` in `docs/plans/voices-and-chance/ledger.md`
**Design:** `M010-design.md`, approved 2026-12-27

## Task status

- [x] Task 1 — Pitches, lengths and dynamics in MIDI
- [ ] Task 2 — The JavaScript module says what each hit takes
- [ ] Task 3 — A reader, the owner hears the demo, and the slice closed

## Definition of Done

- [ ] Pitches, lengths and dynamics are written to MIDI, and one finer than a semitone sounds at its pitch
- [ ] What the engine cannot write is refused
- [ ] A hit in the JavaScript module says its voice, step, length and dynamic, drawn or not
- [ ] The owner has heard the demo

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

Every task runs every token before its commit, those of the other slices included, since CI does. `conformance` and `random` build in one folder, so they run one after the other. The Python evaluator is
changed from the language design, the schemas and the cases alone, by a subagent that does not read `src/`, `include/`, `tests/` or `docs/plans/`.

## Task 1 — Pitches, lengths and dynamics in MIDI

**Closes:** VC31.
**Files:** `examples/midi-engine/`, `examples/pieces/`, `docs/command.md`, `docs/library.md`.
**Consumes:** `PerformedLane::origin`, and the `Sounding` of S02.
**Produces:** a declaration with `notes`, `lengths`, `dynamics` and all five kinds of law; pitch bend in the MIDI writer.

1. Tests, seen failing, on the file read back: each note's pitch from its number and bend, for every case; its length, cut by the next note that sounds and by the end; a louder mark is a greater velocity, and an accent greater than none on the same mark,
   `fff` included; ahead and live alike, and live allocating nothing; more than 15 tuned sounds and melodic lanes refused.
2. The engine and the MIDI writer.
3. The demo as a piece in `examples/pieces/`. The pages, with what bend cannot do.
4. Every token, evidence, commit.

## Task 2 — The JavaScript module says what each hit takes

**Closes:** VC40.
**Files:** `web/`, `tools/compare_web.py`, `docs/javascript.md`.

1. Tests, seen failing: over every case, each hit has the voice, step, length and dynamic that `hitAt` gives, drawn or not, and a lane that gives none has none.
2. The module and its page.
3. Every token, evidence, commit.

## Task 3 — A reader, the owner hears the demo, and the slice closed

**Closes:** no row of its own; it closes the slice.
**Files:** the pages, `examples/pieces/`, plans.

1. A reader who has not seen the repository writes a melody in two scales from the README alone. Mend what stops them.
2. **Planned pause.** The owner hears the demo. What they ask for is done, or halts the run where it would widen the slice.
3. Every token, evidence, the definition of done ticked, the slice closed, commit.

## Coverage

| Definition of done | Task |
|---|---|
| Pitches, lengths and dynamics are written to MIDI, and one finer than a semitone sounds at its pitch | 1 |
| What the engine cannot write is refused | 1 |
| A hit in the JavaScript module says its voice, step, length and dynamic, drawn or not | 2 |
| The owner has heard the demo | 3 |
