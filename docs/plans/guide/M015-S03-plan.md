---
class: gated
---

# M015/S03 — The page of a spec

**Slice:** M015/S03 in `docs/plans/guide/ledger.md`

**Design:** `docs/plans/guide/M015-S01-design.md`

## Task status

- [x] Task 1 — The colours and type
- [x] Task 2 — The owner's approval, and the milestone's last slice closed

## Definition of Done

- [x] The page that `groovespec page` writes has the colours of the style guide, in light and dark, and serif text with fonts that the reader's machine has
- [x] It is still one file that runs no script and asks the network for nothing, and every test of M013 passes
- [x] In print it is still black on white, with no lane cut from its hits
- [x] The colours of the site and of the page are compared by a test, so that one cannot change without the other
- [x] The owner has looked at the pages of `gathering.json` and of one of the Greek pieces, and approved them

## Validation

Tokens `format`, `doc-discipline`, `unit`, `asan`, `gcc`, `conformance`, `wasm` and `guide`, each as in `.jk/validations.yml`, with `GITHUB_BASE_REF=main` for `doc-discipline`. Every other token runs once more before the slice is closed.

## Task 1 — The colours and type

**Files:** `tools/groovespec/page.cpp`, `web/site/test/spec-page.mjs`, `docs/command.md`, `docs/site-style.md`.

**Consumes:** `web/site/src/colours.css` from M015/S02.

1. Tests, seen failing: every colour that the page of a spec has on a screen is the one of the same name in `colours.css`, in light and in dark, and the text is serif. Change one in either file and see it fail.
2. Change the values and faces in `page.cpp`. In print it stays black on white. The tests of M013 pass unchanged, on a screen and in print.

## Task 2 — The owner's approval, and the milestone's last slice closed

1. Make the pages of `examples/pieces/gathering.json` and the First Delphic Hymn, and pictures of both in light, in dark and in print. **Stop, and ask the owner.** This is the second stop.
2. Mend what the owner asks for. Run every token. Evidence, boxes, rows, and commit.
