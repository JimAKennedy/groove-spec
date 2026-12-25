---
class: gated
---

# M008/S01 — plan: drum specs are held to their meaning

**Slice:** `M008/S01` in `docs/plans/voices-and-chance/ledger.md`
**Design:** `M008-design.md`, approved 2026-12-25

## Task status

- [x] Task 1 — What a drum spec needs is recorded
- [ ] Task 2 — Version 4 is read, with a title and comments
- [ ] Task 3 — Random specs are compared, and the slice closed

## Definition of Done

- [ ] A version 4 document is read, and every case that performs gives the same result with its version raised to 4
- [ ] `groovespec needs` gives the declaration it gave before for every case that existed before the slice
- [ ] Random valid and refused specs give the same answer in both evaluators, in CI, from a seed that is printed, and a planted difference is seen to fail
- [ ] A period beyond one evaluator's own limit is not counted as a difference
- [ ] A document may have a title and comments from version 4, and they change nothing that it plays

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

## Task 1 — What a drum spec needs is recorded

**Closes:** VC03.
**Files:** create `tests/fixtures/needs.txt`; change `tests/cases.h` and `tests/command_needs_test.cpp`.
**Produces:** one line for each case that performs, its name and the declaration `groovespec needs` gives; `performingCases()`
naming the README's cases by their markers and not by where they stand.

1. Name the README's cases by their markers.
2. Write the file from the command as it is on `main`, before anything else in the slice changes.
3. The test `CommandNeeds.AsksOfADrumSpecWhatItAlwaysDid`: every line of the file has its case, and the case's declaration is
   that line, compared as text. See it fail on a line changed by hand and on one with no case.
4. Every token, evidence, commit.

## Task 2 — Version 4 is read, with a title and comments

**Closes:** VC01, VC02, VC05.
**Files:** `docs/language-design.md` (§4, §4.2, §4.3), `schema/groove-spec.schema.json`, `conformance/`, `conformance/README.md`,
`include/groovespec/document.h`, `src/read.cpp`, `python/groovespec/reading.py`, `tools/run_conformance.py`,
`tools/check_schema.py`, `tests/`, `README.md`.
**Consumes:** `performingCases()` from task 1.
**Produces:** `kNewestVersion` 4 in both readers; `Document::title`, `Document::comment`, `Lane::comment` and
`Passage::comment`, each an `std::optional<std::string>`; `document4`, `lane4`, `passage4` and `statement4` in the schema.

1. The design: version 4 has every rule of version 3 and adds `title` at the root, and `comment` at the root, in a lane and in a
   passage. Each is a string, empty or not. Its value is judged where §4.2 reads values: in a lane and a passage in the order
   written, and at the root `title` and then `comment` after `schemaVersion`'s own checks and the root's keys, before `ensemble`.
2. The schema, and cases: each key where it may stand; each in version 3, refused as the stray key it was; each of a wrong
   type; an escape and a letter beyond ASCII in one; a `comment` in an expression, a statement, an entry and a meter, each refused.
3. Move `newer-version` and `newer-version-before-stray-key`, the document `newer-version.json` and the tests that expect version 4
   to be refused, to version 5. Change no other case.
4. The raised versions: both runners perform each case that performs, and whose version is 1 to 3, once more with it raised to
   4, and expect the same. See each fail with version 4 made to mean something else.
5. The library, then the Python evaluator by an isolated subagent.
6. Every token, evidence, commit.

## Task 3 — Random specs are compared, and the slice closed

**Closes:** VC04.
**Files:** create `tools/compare_random.py`; change `.github/workflows/ci.yml`, `docs/plans/voices-and-chance/`.
**Consumes:** `compare` of `tools/compare_command.py`.
**Produces:** `python3 tools/compare_random.py <groovespec> [--seed N] [--count N]`, the token `random`.

1. Make specs of every version from a seed: patterns of every operator nested to four levels and beyond, names that are there, missing
   and circular, meters in each form, accents, passages and arrangements, every process, and declarations. Then break some by one
   change to their tree: a key dropped, added or renamed, a value of another type or out of range.
2. Print the seed first, and with a difference the spec whole and how to run it again alone. Without `--seed`, take one from the clock,
   so that CI looks at new specs each time. Say how many performed and how many were refused of each kind, and fail when either is
   too few to mean anything.
3. Pass over `period-too-long` and `too-much-work`, which are an evaluator's own, and count them.
4. See it fail on a difference planted in a copy of one evaluator: one that performs wrongly, and one that refuses wrongly.
5. A step in CI's `conformance` job. About half a minute on one machine.
6. Every token, evidence, the definition of done ticked, the slice closed, commit.

## Coverage

| Definition of done | Task |
|---|---|
| Version 4 is read, and changes nothing | 2 |
| `needs` as before | 1 |
| Random specs, a planted difference, periods passed over | 3 |
| Title and comments | 2 |
