---
class: gated
---

# M006/S04 — plan: chapters 2 to 4

**Slice:** `M006/S04` in `docs/plans/guide/ledger.md`
**Design:** none: `vision.md` lists what each chapter teaches, and `M006-S03-design.md` has the form.

## Task status

- [x] Task 1 — Chapter 2, patterns from parts
- [x] Task 2 — Chapter 3, accents and meter
- [ ] Task 3 — Chapter 4, passages

## Definition of Done

- [ ] A reader can combine, rotate, name and invert patterns; accent from a pattern and from the meter; and put passages in order in different meters
- [ ] Each of its chapters ends with an exercise, and its model answer passes
- [ ] Each chapter is in the drift map against the sources it is about
- [ ] Each sentence about behaviour that a reader relies on cites a test, and the page does not show the citation

## Validation

| Token | Command |
|---|---|
| `format`, `doc-discipline`, `conformance`, `wasm`, `guide` | as `.jk/validations.yml` has them |

## Each task

**Files:** create `docs/guide/0N-name.md`; change `.github/docs-drift-map.yml`.

1. Write the chapter in the form of chapter 1, whose length and tone the owner approved: a live spec for each idea, something to change in it, one spec that is refused with the library's sentence
   quoted, and at least one exercise with a hint and an answer. Only what earlier chapters taught is used without being explained.
2. Read each cited test, and see that it shows what the sentence says. Where the proof is a conformance case, the comment names the case.
3. Map the chapter to the schema and to the headers it is about.
4. Tokens `conformance`, `guide` and `doc-discipline`. The first and the page test every spec; the exercises' answers are right and their starts are not.
5. Open the chapter in Chrome, and look at each grid beside the sentence about it.

| Chapter | Teaches | Mapped to |
|---|---|---|
| 2 | `residue`, `fixed`, `cells`, `rotate`, `union`, `intersect`, `complement`, names, depth, unequal lengths | the schema, `pattern.h`, `expression.h` |
| 3 | `accent`, levels, version 2, `meter` and its levels, groups | the schema, `document.h` |
| 4 | `passages`, `arrangement`, a meter of its own, `pulses` and `of` | the schema, `document.h`, `perform.h` |

Task 1 closes nothing; task 3 closes GG28 and GG29.

## Coverage

| Definition of done | Task |
|---|---|
| Combine, rotate, name, invert; accent from both; passages in different meters | 1, 2, 3 in turn |
| An exercise each | step 1 |
| The drift map | step 3 |
| Citations | step 2; the page's test that no comment reaches it is S03's |
