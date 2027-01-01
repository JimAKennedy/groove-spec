---
class: gated
---

# M017/S04 — plan: the guide teaches both

**Slice:** `M017/S04` in `docs/plans/weights-by-sieve/ledger.md`
**Classification:** bounded. Its definition of done is its design

## Task status

- [ ] Task 1 — The chapter, the reference and the README, and the slice closed

## Definition of Done

- [ ] The chapter on scales has a spec that favours a chord, which the reader can play and change on the page
- [ ] The chapter says when to name the note a sieve counts from, and shows one sieve used by two lanes that start on different notes
- [ ] The reference pages have `where`, `else`, `weight` and `origin` in a law for `pitch`, with their refusals
- [ ] The README says what version 9 adds

## Validation

| Token | Command |
|---|---|
| `format` | `pre-commit run --all-files` |
| `doc-discipline` | `cmake -S examples/midi-engine -B build-docs -DCMAKE_BUILD_TYPE=Release -DGROOVESPEC_BUILD_TOOLS=ON && cmake --build build-docs --parallel && python3 tests/reference_test.py && jk-standards all && python3 tools/check_documented.py` |
| `schema` | `python3 tools/check_schema.py` |
| `conformance` | `python3 tests/guide_specs_test.py && python3 tools/run_conformance.py && cmake -S . -B build-command -DCMAKE_BUILD_TYPE=Release -DGROOVESPEC_BUILD_TESTS=OFF && cmake --build build-command --parallel && python3 tools/compare_command.py build-command/tools/groovespec/groovespec` |
| `guide` | `python3 tools/check_guide.py` |
| `references` | `python3 tests/references_test.py && python3 tools/check_references.py` |

`doc-discipline` runs with `GITHUB_BASE_REF=main`.

## Task 1 — The chapter, the reference and the README, and the slice closed

**Closes:** WS22.
**Files:** `docs/guide/18-a-scale-from-a-sieve.md`, `docs/reference/`, `tools/reference_examples.py`, `README.md`, and whatever else names the newest version.
**Consumes:** the forms of S02 and S03, and *two chords*.

1. Chapter 18 has a live spec that favours a chord and says what `in` counts, and one where two lanes that start on different notes share one sieve, with when an `origin` is worth naming. An exercise has the reader favour another chord, and its answer is checked as the others are.
2. The refusals of `where`, `else`, `weight` and `origin` are on the page of refusals, each with an example that can be mended, and the test that nothing is missing there passes.
3. The README has a short section on each form, its documents cases, and says what version 9 adds.
4. Every token, evidence, the definition of done ticked, the slice closed, commit.

## Coverage

| Definition of done | Task |
|---|---|
| The chapter on scales has a spec that favours a chord, which the reader can play and change on the page | 1 |
| The chapter says when to name the note a sieve counts from, and shows one sieve used by two lanes that start on different notes | 1 |
| The reference pages have `where`, `else`, `weight` and `origin` in a law for `pitch`, with their refusals | 1 |
| The README says what version 9 adds | 1 |
