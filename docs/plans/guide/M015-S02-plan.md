---
class: gated
---

# M015/S02 — The look

**Slice:** M015/S02 in `docs/plans/guide/ledger.md`

**Design:** `docs/plans/guide/M015-S01-design.md`

## Task status

- [x] Task 1 — The type and colours of the pages
- [x] Task 2 — The live specs
- [ ] Task 3 — The style guide, the owner's approval, and the slice closed

## Definition of Done

- [ ] The pages have the type and colours of Poly's guide, in light and dark, and headings are 2 to 4 points smaller than in the trial
- [ ] The editor, the grid, its buttons and its messages have the same colours, and nothing is told by colour alone
- [ ] The check for accessibility finds no fault in any page, in light or dark, with a piece playing and with a mistake
- [ ] The fonts are served by the site itself, and a page without them can be read and loses nothing
- [ ] One page says what the colours, type and sizes are and what each is for, and where ours differ from Poly's and why, and a change to the stylesheet without it is refused
- [ ] The owner has looked at a chapter, the empty page and the references, in light, in dark and on a phone, and approved them

## Validation

Tokens `format`, `doc-discipline`, `conformance`, `wasm` and `guide`, each as in `.jk/validations.yml`, with `GITHUB_BASE_REF=main` for `doc-discipline`. Every other token runs once more before the slice is closed.

## Task 1 — The type and colours of the pages

**Files:** `web/site/src/style.css`, new `web/site/src/colours.css`, `web/site/astro.config.mjs`, `web/site/test/looks.mjs`.

1. Tests, seen failing: the size of each heading on a wide window and on a phone is the design's; the text is set in Source Serif 4, the menus in Inter and specs in JetBrains Mono, all served by the site;
   with the fonts blocked, no text is cut and nothing is lost.
2. Write `colours.css` with the values of the design and nothing else, so that S03 can read it, and the stylesheet that uses them.
3. The accessibility check passes on every page in both schemes. A value moves by a shade where it asks for it, and the evidence says which.

## Task 2 — The live specs

**Files:** `web/site/src/style.css`, `web/site/test/looks.mjs`, `web/site/test/anyone.mjs`.

1. The editor, grid, buttons, refusals and verdicts take the colours. The tests that an accent, a rest and a muted lane are told by shape pass unchanged.
2. The accessibility check passes with a piece playing, with a mistake and with an exercise checked, in both schemes.

## Task 3 — The style guide, the owner's approval, and the slice closed

**Files:** new `docs/site-style.md`, `.github/docs-drift-map.yml`, the evidence, the ledger.

1. Write the style guide: what each colour, face and size is for, where ours differ from Poly's and why. Tie it to `colours.css` and `style.css`, and see `doc-drift` refuse a change to one alone, in a throwaway worktree.
2. Take pictures of a chapter, the empty page and the references, in light, in dark and on a phone. **Stop, and ask the owner.** This is the first of the two stops agreed on.
3. Mend what the owner asks for. Run every token. Evidence, boxes, rows, and commit.
