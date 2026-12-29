---
class: gated
---

# M007/S02 — Chapters 12 and 13: your own engine, JavaScript and Python

**Slice:** M007/S02 in `docs/plans/guide/ledger.md`

**Design:** `docs/plans/guide/M007-design.md`

## Task status

- [x] Task 1 — What the chapters stand on
- [x] Task 2 — Chapter 12, your own engine
- [ ] Task 3 — Chapter 13, JavaScript and Python, and the slice closed

## Definition of Done

- [ ] Chapter 12 follows the example engine through reading, refusing, declaring, playing ahead and playing live, and says which calls are safe in an audio callback
- [ ] Chapter 13 calls the JavaScript module and the Python evaluator, and says what the second leaves out
- [ ] Every excerpt is copied from code that CI compiles and runs, and none is typed into the page

## Validation

Tokens `format`, `doc-discipline`, `conformance`, `wasm`, `guide` and `examples`, each as in `.jk/validations.yml`, with `GITHUB_BASE_REF=main` for `doc-discipline`. Every other token runs once more before the slice is closed.

## Task 1 — What the chapters stand on

**Files:** `tools/guide_specs.py`, `tools/fill_docs.py`, `tools/check_documented.py`, `jk-standards.yaml`, `examples/midi-engine/CMakeLists.txt`, `examples/midi-engine/test/drums_live.cpp` (new),
`python/example.py` (new), `tools/run_conformance.py`, `docs/library.md`.

**Produces:** the path "Your own engine"; `drums` as a program that a document can run; the regions `perform` and `hits` in `python/example.py`.

1. Test, seen failing: `drums_live.cpp` takes in `drums.cpp` and plays specs live in blocks, counting what is allocated. It fails with one allocation put into the loop, and passes without.
2. `python/example.py` performs a spec and lists its hits in time, and compares them with those of the example engine's rule: each entry's lanes from pulse 0. `run_conformance.py` runs it, and fails when it does. Seen failing with one number changed.
3. `CMakeLists.txt` and `docs/library.md` name `v7.0.0`. The example engine is built from that release as another project would fetch it.
4. The path is added to `PATHS`. `drums` is added to the programs of `fill_docs.py`; it has no options, so `check_documented.py` leaves it out.

## Task 2 — Chapter 12, your own engine

**Files:** `docs/guide/12-your-own-engine.md`, `docs/library.md`, `docs/javascript.md`, `README.md`, `jk-standards.yaml`, `.github/docs-drift-map.yml`.

1. The sections of `docs/library.md` on building, declaring, reading, what there is, playing ahead and playing live move to the chapter, and are rewritten for a reader of the guide: a goal, what each step gives, and what it prints.
2. New in it: `drums` run on a good spec, a wrong one and one that it cannot play; and a table of the calls that may be made in an audio callback, each with the test that proves it.
3. `docs/library.md` keeps voices, tuning, lanes that change, chance and the tables. It says at its start where the rest is. A link to a section that moved leads to the chapter.
4. The chapter is one of the generated documents, and is mapped to the headers and to `drums.cpp`.

## Task 3 — Chapter 13, JavaScript and Python, and the slice closed

**Files:** `docs/guide/13-from-javascript-and-python.md`, `docs/javascript.md`, `jk-standards.yaml`, `.github/docs-drift-map.yml`.

1. Getting the module, performing, playing and marking a mistake move from `docs/javascript.md`. Python is new, from `python/example.py`.
2. What the Python evaluator leaves out: a sentence for each refusal, and speed. Each is checked: it gives `kind` and `pointer` and no `reason`.
3. `docs/javascript.md` keeps the members of a hit, the limits, and the table of names.
4. Look at both pages on a screen and at the width of a phone. Run every token. Evidence, boxes, rows, and commit.

## Coverage

| Done when | Task |
|---|---|
| Chapter 12 follows the engine, and says what is safe in a callback | 1, 2 |
| Chapter 13 calls both, and says what Python leaves out | 1, 3 |
| Every excerpt is from code that CI runs | 1, 2, 3, held by `generated-freshness` |
