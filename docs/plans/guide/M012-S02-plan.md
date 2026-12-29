---
class: gated
---

# M012/S02 — Chance, and whether it repeats

**Slice:** M012/S02 in `docs/plans/guide/ledger.md`

**Design:** `docs/plans/guide/M012-design.md`

## Task status

- [x] Task 1 — A path that leads back, and exercises with chance in them
- [ ] Task 2 — Chapter 16, chance
- [ ] Task 3 — Chapter 17, repeat or redraw, and the slice closed

## Definition of Done

- [ ] The path says at its start that it goes beyond a fixed drum rhythm, and links back to the drum path
- [ ] One passage is played twice with `repeat` and twice with `redraw`, side by side on the grid, and a test shows that the two playings are equal in the first and differ in the second
- [ ] A reader can say what `loop`, `again` and the seed each decide
- [ ] Each chapter starts from a spec the reader has met, and ends with an exercise whose model answer passes

## Validation

Tokens `format`, `doc-discipline`, `conformance`, `wasm` and `guide`, each as in `.jk/validations.yml`, with `GITHUB_BASE_REF=main` for `doc-discipline`. `references` runs too. Every other token runs once more before the slice is closed.

## Task 1 — A path that leads back, and exercises with chance in them

**Files:** `tools/guide_specs.py`, `web/site/chapters.mjs`, `web/site/pages.mjs`, `web/site/src/same.js`, `web/site/test/unit.mjs`.

**Produces:** in `PATHS`, "Chance and sieves", with version 7 and chapters that build on others. What it says of itself has a link to chapter 1, which works on the chapter and on the front page.

1. Tests, seen failing: what a path says is HTML in `chapterOf(…).path.html`, its link turned as any other of the chapter is; two loops with laws that agree for their first bars and differ in the ninth are not the same.
2. `courseOf` compares a loop with a law for at least 64 whole notes, since its draws never come round.
3. Tokens `guide` and `conformance`.

## Task 2 — Chapter 16, chance

**Files:** `docs/guide/16-chance.md`, `.github/docs-drift-map.yml`.

1. It starts from `leaning-hat` of chapter 3. In order: `keep` and `seed`; the same seed gives the same hits everywhere, and another seed others; `in` keeps some hits certain; ghost notes, a small chance over a full pattern; weights over voices; raising a
   chance only adds hits.
2. One example is refused on purpose, a law with no seed, and the chapter quotes its sentence.
3. An exercise whose answer depends on one seed, with a hint and a model answer.
4. Tokens `guide`, `conformance` and `doc-discipline`.

## Task 3 — Chapter 17, repeat or redraw, and the slice closed

**Files:** `docs/guide/17-repeat-or-redraw.md`, `.github/docs-drift-map.yml`, `web/site/test/unit.mjs`, `tests/guide_specs_test.py`, `docs/plans/guide/evidence/M012-S02.md`, `docs/plans/guide/ledger.md`.

1. It starts from `starts-again` of chapter 4, which plays a passage twice. In order: `again` is asked for, and leaving it out is refused; `repeat` and `redraw`, in two boxes of a passage of one bar played twice, so that both playings stand side by side; `loop`; a table of what the seed,
   `again` and `loop` each decide.
2. Tests, seen failing on the two specs swapped: the library and the Python evaluator each find the two playings equal with `repeat` and different with `redraw`, and the first playing of both the same.
3. An exercise with a hint and a model answer.
4. Every token of `.jk/validations.yml` runs, and the slice is closed as S01 was.
