---
class: gated
---

# M012/S03 — A scale from a sieve, and a piece

**Slice:** M012/S03 in `docs/plans/guide/ledger.md`

**Design:** `docs/plans/guide/M012-design.md`

## Task status

- [x] Task 1 — The page plays notes, lengths and dynamics
- [x] Task 2 — The grid shows them and says them, and exercises compare them
- [ ] Task 3 — Chapter 18, a scale from a sieve
- [ ] Task 4 — Chapter 19, a piece in two fields, and the slice closed

## Definition of Done

- [ ] A reader can write a pitch sieve, choose from it, and move to other moduli in the next passage, and the page plays its pitches
- [ ] What the chapters say of Xenakis cites a published source that has been read
- [ ] The path ends with a whole piece, which the owner has heard and approved
- [ ] Each chapter starts from a spec the reader has met, and ends with an exercise whose model answer passes

## Validation

Tokens `format`, `doc-discipline`, `conformance`, `wasm`, `guide` and `examples`, each as in `.jk/validations.yml`, with `GITHUB_BASE_REF=main` for `doc-discipline`. `references` runs too. Every other token runs once more before the slice is closed.

## Task 1 — The page plays notes, lengths and dynamics

**Files:** `web/site/src/notes.js`, `web/site/src/drums.js`, `web/site/src/player.js`, `web/site/src/box.js`, `web/site/test/unit.mjs`, `web/site/test/sound.mjs`.

**Produces:** `frequencyOf(origin, unit, step)` in hertz; `loudnessOf(level, dynamic)`; `box.sound(hit)` with `lasts`, in whole notes, beside `drum` and `speed`.

1. Tests, seen failing: A4 is 440 Hz and C4 is note 60, as in `midi-engine`; steps count up from the origin in the lane's unit; of two hits with one mark the accented is louder, and of two marks the later in the list of eight; in Chrome each note of `two-fields` starts at the speed of its
   pitch, and stops after its length or at the next hit of its lane, whichever is sooner.
2. A lane with an origin plays a plucked tone made in the page. One with no lengths holds each note for a pulse, as `midi-engine` does. A drum that has lengths stops after them, and one that has none rings as it does today.
3. Token `guide`.

## Task 2 — The grid shows them and says them, and exercises compare them

**Files:** `web/site/src/grid.js`, `web/site/src/box.js`, `web/site/src/style.css`, `web/site/src/same.js`, `web/site/src/verdict.js`, `web/site/test/unit.mjs`, `web/site/test/page.mjs`.

1. Tests, seen failing: a mark of a lane with an origin is as high as its step within the lane's range, and as wide as the note is heard; its lengths and dynamics are said to a screen reader; two pieces that differ only in a length, a dynamic, an origin or a unit are not the same, and an exercise says which.
2. A louder mark is thicker in a lane of notes and taller in a lane of drums. A lane without dynamics looks as it does today.
3. Token `guide`.

## Task 3 — Chapter 18, a scale from a sieve

**Files:** `docs/guide/18-a-scale-from-a-sieve.md`, `docs/references.md`, `.github/docs-drift-map.yml`.

1. It starts from a tuned drum of chapter 14. In order: an origin makes a note of a step; a scale is a pattern over steps, and the major scale is a `residue`; a sieve joins residues that do not agree on an octave; `"pitch": "any"` draws from it; other moduli in the next passage, with `like`; lengths and dynamics.
2. It cites Besada (2022), paragraphs 5.8 and 5.14, for a scale made by a sieve and for a change of moduli. Both have been read.
3. An exercise with a hint and a model answer.
4. Tokens `guide`, `conformance`, `references` and `doc-discipline`.

## Task 4 — Chapter 19, a piece in two fields, and the slice closed

**Files:** `docs/guide/19-a-piece-two-fields.md`, `.github/docs-drift-map.yml`, `docs/plans/guide/evidence/M012-S03.md`, `docs/plans/guide/M012-decisions.md`, `docs/plans/guide/ledger.md`.

1. It makes `examples/pieces/two-fields.json` a section at a time, as chapters 9 to 11 make theirs, and ends with the whole of it. The owner approved it by ear in M010, and chose it for this chapter.
2. An exercise with a hint and a model answer.
3. Every token of `.jk/validations.yml` runs, and the slice is closed as S01 was.
