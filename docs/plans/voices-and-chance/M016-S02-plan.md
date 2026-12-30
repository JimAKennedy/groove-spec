---
class: gated
---

# M016/S02 — plan: a section has a length of its own

**Slice:** `M016/S02` in `docs/plans/voices-and-chance/ledger.md`
**Design:** `M016-design.md`, from "S02: writing it" on, approved by the owner on 2026-12-30

## Task status

- [ ] Task 1 — `length` and `times`, in both evaluators
- [ ] Task 2 — The programs, the random specs and *Achorripsis*
- [ ] Task 3 — The README and the guide teach the plain form first, and the slice closed

## Definition of Done

- [ ] The design settles, and the owner approves before code: how a length is written and which are refused, what `maxEntries` counts, what becomes of a `times` too large to lay out, and where a problem in a repeated entry is reported
- [ ] A version 8 entry gives its length as exactly one of `bars`, `pulses` with `of`, or `length` in whole notes
- [ ] An entry with `times` performs exactly as that many entries written out: the same starts, playings, draws and cells of a grid
- [ ] A grid has a cell for each section, so a row beside `"times": 28` has 28
- [ ] Every document of an earlier version performs as before, and with its version raised to 8
- [ ] *Achorripsis* names no lane in its arrangement, and has the 3,788 notes it had before
- [ ] The README and the guide give `length` for a section, and keep `of` for a length that is a lane's own, such as one walk up a scale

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

## Task 1 — `length` and `times`, in both evaluators

**Closes:** VC45, and VC46 but for the random specs.
**Files:** `docs/language-design.md` (§3.7, §3.10, §4 to §4.3), `schema/groove-spec.schema.json`, `conformance/`, `conformance/README.md`, `include/groovespec/document.h`, `src/read.cpp`, `src/capabilities.cpp`, `python/groovespec/reading.py`, `perform.py` and `capabilities.py`, `tests/`.
**Produces:** version 8 of the schema of a spec; `Entry::length`, a pulse or nothing, and `Entry::times`, both last in `Entry`; `Performance::arrangement` with one `PlacedPassage` for each section. A declaration stays at version 7.

1. The rules into the language design, then the schema. The `newer-version` cases and `tests/documents/unsupported/newer-version.json` move to version 9, and the runners raise each case to version 8.
2. The cases, their expected values from a script that uses neither evaluator. Lengths: in whole notes with and without a meter, not reduced, no whole number of bars, no whole number of a lane's pulses, beside `bars` or `pulses`, `of` with it, each wrong shape, and in version 7. `times`: with each of the
   three lengths, 1, between other entries of the same passage, with laws that repeat and redraw, with a grid whose rows have cells of one, two and none, rows too short and too long, a cell beside a law, each wrong value, and in version 7. `maxEntries` met and exceeded by sections. Each case with `times` that performs is paired
   with its entries written out, and the two expect the same. See the library fail on them.
3. The reader and the evaluation. A `times` too large for the limit on work is refused as `too-much-work` at its entry, before anything is laid out, and a test says so for the greatest integer, with a grid and without. A row is compared with the sum of `times` without allocating.
4. The Python evaluator, by an isolated subagent, which reads the language design, the schemas and the cases, and nothing else.
5. Every token, evidence, commit.

## Task 2 — The programs, the random specs and *Achorripsis*

**Closes:** VC46, VC47.
**Files:** `tools/groovespec/page.cpp`, `tools/compare_random.py`, `examples/xenakis-studies/02-achorripsis-196-cells.json` and `README.md`, `tests/command_page_test.cpp`, `docs/command.md`.
**Consumes:** `Entry::times`, and a performance with one item for each section.

1. A test, seen failing: the page of a spec with a grid and `times` is that of the same spec with its entries written out, but for the text of the spec.
2. `density` takes its columns from the sections.
3. Random specs have both keys, and each with `times` that performs is compared with the same spec written out.
4. *Achorripsis* gets version 8 and one entry, `{"passage": "field", "length": "13/2", "times": 28}`. Its MIDI file is the same, byte for byte, which `check_files.py` says.
5. Every token, evidence, commit.

## Task 3 — The README and the guide teach the plain form first, and the slice closed

**Closes:** VC48.
**Files:** `README.md`, `docs/guide/04-passages.md`, `docs/guide/20-a-field-that-changes.md`, `tools/guide_specs.py`, `tests/guide_specs_test.py`, `web/site/test/unit.mjs`, `docs/library.md`, plans.

1. The test of the drum path refuses voices, chance and pitch there, and no longer a version. See it fail on a drum chapter with a voice.
2. Chapter 4 gives `length` for a section that is no whole number of bars, and keeps `of` for a length that is a lane's own. Chapter 20 gives `times` with a grid. The README does as chapter 4.
3. Every page that names the newest version names 8.
4. Every token, evidence, the definition of done ticked, the slice closed, commit.

## Coverage

| Definition of done | Task |
|---|---|
| The design settles, and the owner approves before code: how a length is written and which are refused, what `maxEntries` counts, what becomes of a `times` too large to lay out, and where a problem in a repeated entry is reported | Settled in `M016-design.md`; 1 puts it into the language design |
| A version 8 entry gives its length as exactly one of `bars`, `pulses` with `of`, or `length` in whole notes | 1 |
| An entry with `times` performs exactly as that many entries written out: the same starts, playings, draws and cells of a grid | 1 and 2 |
| A grid has a cell for each section, so a row beside `"times": 28` has 28 | 1 and 2 |
| Every document of an earlier version performs as before, and with its version raised to 8 | 1 |
| *Achorripsis* names no lane in its arrangement, and has the 3,788 notes it had before | 2 |
| The README and the guide give `length` for a section, and keep `of` for a length that is a lane's own, such as one walk up a scale | 3 |
