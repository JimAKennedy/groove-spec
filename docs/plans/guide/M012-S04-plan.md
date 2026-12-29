---
class: gated
---

# M012/S04 — A field that changes

**Slice:** M012/S04 in `docs/plans/guide/ledger.md`

**Design:** `docs/plans/guide/M012-design.md`

## Task status

- [ ] Task 1 — An exercise sees a change that comes late
- [ ] Task 2 — Chapter 20, a field that changes, and the slice closed

## Definition of Done

- [ ] A reader can change the moduli of a sieve from a bar on within a passage, and say what happens to the notes chosen from it
- [ ] A reader can move a chance over a span of bars, and give chances by lane and by section in a grid
- [ ] The chapter ends with a whole piece written as densities, which the owner has heard and approved
- [ ] It starts from a spec the reader has met, and ends with an exercise whose model answer passes

## Validation

Tokens `format`, `doc-discipline`, `conformance`, `wasm`, `guide` and `examples`, each as in `.jk/validations.yml`, with `GITHUB_BASE_REF=main` for `doc-discipline`. `references` runs too. Every other token runs once more before the slice is closed.

## Task 1 — An exercise sees a change that comes late

**Files:** `web/site/src/same.js`, `web/site/test/unit.mjs`.

1. Tests, seen failing: two loops are not the same when one of them has a `then` at bar 101; nor when a chance moves in bars 100 to 200 of one and not of the other.
2. `courseOf` counts a loop as settled after its last `then` and after the end of every span, and takes the period of each stretch into its round.
3. Token `guide`.

## Task 2 — Chapter 20, a field that changes, and the slice closed

**Files:** `docs/guide/20-a-field-that-changes.md`, `.github/docs-drift-map.yml`, `docs/plans/guide/evidence/M012-S04.md`, `docs/plans/guide/M012-decisions.md`, `docs/plans/guide/ledger.md`.

1. It starts from `drawn` of chapter 18. In order: `then` with `moduli` in the scale of a law, and what becomes of the notes; the same in a rhythm; a modulus that the sieve does not have, refused, with its sentence quoted; a chance that moves over a span; a `grid` of chances by lane and by section.
2. It ends with the whole of `examples/pieces/gathering.json`, which the owner approved by ear in M011.
3. An exercise with a hint and a model answer.
4. Every token of `.jk/validations.yml` runs, and the slice is closed as S01 was.
