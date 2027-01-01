---
class: gated
---

# M017/S02 — plan: weights can be given by a sieve

**Slice:** `M017/S02` in `docs/plans/weights-by-sieve/ledger.md`
**Design:** `M017-design.md`, approved by the owner on 2027-01-01, the part on S02

## Task status

- [x] Task 1 — `where` and `else`, in both evaluators
- [x] Task 2 — The random specs, and the slice closed

## Definition of Done

- [x] The design settles, and the owner approves before code: the form as S01 left it, when the weights are added up, and where each refusal points
- [x] Every document of an earlier version performs as before, and with its version raised to 9
- [x] A law for `pitch` can give weights with `where` and `else`, and the first item whose `in` contains a step gives its weight
- [x] For random scales, ranges and weights, a law with `where` performs exactly as the same law with its weights written out, in both evaluators
- [x] An `in` that contains none of the scale's steps is allowed, and never adds a step
- [x] A sum of 0 or above 2147483647 is refused by name, for each scale of a `then`, though it shows only when the sieves have been worked out
- [x] In a document of an earlier version the new form is malformed, as it is today
- [x] `groovespec page` says in words which notes a law favours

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

## Task 1 — `where` and `else`, in both evaluators

**Closes:** WS02, WS03, WS04, WS05, WS06, WS07, WS08, WS10, WS11, WS12, WS13.
**Files:** `docs/language-design.md` (§3.10, §4 to §4.3), `schema/groove-spec.schema.json`, `conformance/`, `conformance/README.md`, `include/groovespec/document.h`, `src/read.cpp`, `src/capabilities.cpp`, `python/groovespec/reading.py`, `perform.py` and `capabilities.py`, `tools/run_conformance.py`, `tests/`, `tools/groovespec/words.cpp`, `README.md` where it names the newest version.
**Produces:** version 9 of the schema; `WeightPlace`, a weight, a pattern and its position, and in `Law` `where`, a list of them, and `otherwise`, a weight, both last. A declaration stays at version 7.

1. The rules into the language design, then the schema. The `newer-version` cases and `tests/documents/unsupported/newer-version.json` move to version 10, and the runners raise each case to version 9.
2. The cases, their expected values from a script that uses neither evaluator, which writes each law out step by step. Performing: one item and several; an item hidden by an earlier one; a weight of 0 in an item and in the `else`; an `in` that holds none of the scale and one that holds steps outside it; with a `from` and without, a tuned
   drum, steps below 0; a `ref`, a `moduli` and a name that only an `in` reaches; `then` with a `from` before it and without; `loop`, `redraw` and `like`; keys in another order. Each without a `then`, which no weights written out can follow, is paired with the law written out, and the two expect the same. Refused: every row of the design's table, in the order that evaluation has, and the form in version 8.
   Capabilities: the operators of an `in` after those of the `from` and before those of a `then`. See the library fail on them.
3. The reader and the evaluation. Unit tests for a `Document` built in code that no text could give, and for a sum beyond 64 bits that cannot be: the range is below 2^31 steps and a weight too, and a test holds the widest.
4. The Python evaluator, by an isolated subagent, which reads the language design, the schemas, the cases and `python/`, and nothing else.
5. The page says "those in *triad* (weight 2), the others (weight 1)". A test, seen failing. It is here and not in the next task because the page's own test refuses a schema with a key that has no words.
6. Every token, evidence, commit.

## Task 2 — The random specs, and the slice closed

**Closes:** WS09.
**Files:** `tools/compare_random.py`.
**Consumes:** `Law::where` and `Law::otherwise`.

1. Random specs have laws in the new form, and each that performs is compared with the same spec with its weights written out step by step, which the script works out from the performance of neither. See it fail on a planted difference in each evaluator and in the writing out.
2. Every token, evidence, the definition of done ticked, the slice closed, commit.

## Coverage

| Definition of done | Task |
|---|---|
| The design settles, and the owner approves before code: the form as S01 left it, when the weights are added up, and where each refusal points | Settled in `M017-design.md`; 1 puts it into the language design |
| Every document of an earlier version performs as before, and with its version raised to 9 | 1 |
| A law for `pitch` can give weights with `where` and `else`, and the first item whose `in` contains a step gives its weight | 1 |
| For random scales, ranges and weights, a law with `where` performs exactly as the same law with its weights written out, in both evaluators | 1 for the cases, 2 for the random specs |
| An `in` that contains none of the scale's steps is allowed, and never adds a step | 1 |
| A sum of 0 or above 2147483647 is refused by name, for each scale of a `then`, though it shows only when the sieves have been worked out | 1 |
| In a document of an earlier version the new form is malformed, as it is today | 1 |
| `groovespec page` says in words which notes a law favours | 1 |
