---
class: gated
---

# M017/S03 — plan: a sieve can count from a named note

**Slice:** `M017/S03` in `docs/plans/weights-by-sieve/ledger.md`
**Design:** `M017-design.md`, approved by the owner on 2027-01-01, the part on S03

## Task status

- [x] Task 1 — `origin` beside a sieve, in both evaluators
- [x] Task 2 — The random specs and two pieces, and the slice closed

## Definition of Done

- [x] The design settles, and the owner approves before code: where an `origin` may stand, which one holds, and where each refusal points
- [x] For random lanes, notes and sieves, a sieve with an `origin` has exactly the steps of the same sieve turned by hand, in both evaluators
- [x] An `origin` can stand beside `from` in a statement and in a law, in an item of their `then`, and beside `in` in an item of `where`, and the nearest holds
- [x] An `origin` is refused by name where the lane has none to measure from, where the distance is not a whole number of the lane's units, and where there is nothing for it to count
- [x] The members of a scale have the numbers they had without the `origin`'s being written
- [x] A small public piece in the new form gives the same MIDI file, byte for byte, as the same piece with its weights written out and its sieves turned by hand, and a test holds it there
- [x] The owner's trial piece in the new form gives the same MIDI file, byte for byte, and the evidence records it without the piece

## Validation

| Token | Command |
|---|---|
| `format` | `pre-commit run --all-files` |
| `doc-discipline` | `cmake -S examples/midi-engine -B build-docs -DCMAKE_BUILD_TYPE=Release -DGROOVESPEC_BUILD_TOOLS=ON && cmake --build build-docs --parallel && python3 tests/reference_test.py && jk-standards all && python3 tools/check_documented.py` |
| `unit` | `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build --parallel && ctest --test-dir build --output-on-failure` |
| `asan` | `cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DGROOVESPEC_SANITIZER=asan && cmake --build build-asan --parallel && ctest --test-dir build-asan --output-on-failure` |
| `gcc` | `cmake -S . -B build-gcc -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER="${GCC_CXX:-g++-16}" && cmake --build build-gcc --parallel && ctest --test-dir build-gcc --output-on-failure` |
| `wasm` | `emcmake cmake -S . -B build-wasm -DCMAKE_BUILD_TYPE=Release && cmake --build build-wasm --parallel && ctest --test-dir build-wasm --output-on-failure --no-tests=error` |
| `fixtures` | `python3 tools/make_fixtures.py --check` |
| `schema` | `python3 tools/check_schema.py` |
| `conformance` | `python3 tests/guide_specs_test.py && python3 tools/run_conformance.py && cmake -S . -B build-command -DCMAKE_BUILD_TYPE=Release -DGROOVESPEC_BUILD_TESTS=OFF && cmake --build build-command --parallel && python3 tools/compare_command.py build-command/tools/groovespec/groovespec` |
| `examples` | `cmake -S examples/midi-engine -B build-examples -DCMAKE_BUILD_TYPE=Debug && cmake --build build-examples --parallel && ctest --test-dir build-examples --output-on-failure --no-tests=error` |
| `guide` | `python3 tools/check_guide.py` |
| `random` | `cmake -S . -B build-command -DCMAKE_BUILD_TYPE=Release -DGROOVESPEC_BUILD_TESTS=OFF && cmake --build build-command --parallel && python3 tools/compare_random.py build-command/tools/groovespec/groovespec` |
| `references` | `python3 tests/references_test.py && python3 tools/check_references.py` |

`doc-discipline` runs with `GITHUB_BASE_REF=main`.

## Task 1 — `origin` beside a sieve, in both evaluators

**Closes:** WS17 but for the random specs, WS18, WS19, WS20.
**Files:** `docs/language-design.md` (§3.9, §3.10, §4 to §4.3), `schema/groove-spec.schema.json`, `conformance/`, `include/groovespec/document.h`, `src/read.cpp`, `src/capabilities.cpp`, `python/groovespec/reading.py` and `perform.py`, `tools/groovespec/words.cpp`, `tests/`.
**Consumes:** version 9 and `WeightPlace` from S02.
**Produces:** `origin`, semitones from middle C or nothing, last in `Choice`, `Law`, `Then` and `WeightPlace`, each as it was written and not as it is inherited.

1. The rules into the language design, then the schema.
2. The cases, from the script of S02, which turns each sieve by hand. Performing: notes above and below the lane's own; quarter tones; two names of one note; in a `pitch` statement and in a law; with each place where an `origin` may stand having one, and taking that of what holds it; a law and a statement with a `then` and no `from`; member 0
   where the sieve is turned past step 0; an engine with no `rotate`. Refused: every row of the design's table, and an `origin` in a `play`'s `then`, in the `where` of a `pitch` statement, and in version 8. See the library fail on them.
3. The reader and the evaluation. A unit test for a unit so fine that the distance is beyond 64 bits, and for a `Document` built in code.
4. The Python evaluator, by the same isolated subagent or another like it.
5. The page says "counted from D4", with a test seen failing: its tests refuse a key that it has no words for, so the words come with the key.
6. Every token, evidence, commit.

## Task 2 — The random specs and two pieces, and the slice closed

**Closes:** WS17, WS21.
**Files:** `tools/compare_random.py`, `examples/pieces/two-chords.json`, `examples/pieces/two-chords.mid`, `examples/midi-engine/test/check_files.py` and a test beside it, `examples/pieces/README.md` if there is one.
**Consumes:** `origin` from task 1.

1. Random specs have origins, and the comparison with the spec written out turns each sieve by hand. See it fail on a planted difference.
2. *Two chords*: a flute and a cello over one scale, first over C major and then over D minor. A test writes it out in version 8 and holds the two MIDI files to be the same, byte for byte.
3. The owner's trial piece, turned to the new form outside the repository, gives the same MIDI file. The evidence says so, and nothing of the piece.
4. Every token, evidence, the definition of done ticked, the slice closed, commit.

## Coverage

| Definition of done | Task |
|---|---|
| The design settles, and the owner approves before code: where an `origin` may stand, which one holds, and where each refusal points | Settled in `M017-design.md`; 1 puts it into the language design |
| For random lanes, notes and sieves, a sieve with an `origin` has exactly the steps of the same sieve turned by hand, in both evaluators | 1 for the cases, 2 for the random specs |
| An `origin` can stand beside `from` in a statement and in a law, in an item of their `then`, and beside `in` in an item of `where`, and the nearest holds | 1 |
| An `origin` is refused by name where the lane has none to measure from, where the distance is not a whole number of the lane's units, and where there is nothing for it to count | 1 |
| The members of a scale have the numbers they had without the `origin`'s being written | 1 |
| A small public piece in the new form gives the same MIDI file, byte for byte, as the same piece with its weights written out and its sieves turned by hand, and a test holds it there | 2 |
| The owner's trial piece in the new form gives the same MIDI file, byte for byte, and the evidence records it without the piece | 2 |
