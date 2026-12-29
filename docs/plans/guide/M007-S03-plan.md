---
class: gated
---

# M007/S03 — Reference pages

**Slice:** M007/S03 in `docs/plans/guide/ledger.md`

**Design:** `docs/plans/guide/M007-design.md`

## Task status

- [x] Task 1 — The two interfaces, from their own comments
- [x] Task 2 — Refusals, and what a declaration can say
- [x] Task 3 — On the site, in place of the old tables, and the slice closed

## Definition of Done

- [x] There is a page for the C++ interface, made from the headers' own comments, and one for the JavaScript interface
- [x] There is a page of every kind of refusal, each with a spec that causes it and the sentence it gives, and one of what a declaration can say
- [x] All are generated, and each public name appears on one

## Validation

Tokens `format`, `doc-discipline`, `conformance`, `wasm` and `guide`, each as in `.jk/validations.yml`, with `GITHUB_BASE_REF=main` for `doc-discipline`. Every other token runs once more before the slice is closed.

## Task 1 — The two interfaces, from their own comments

**Files:** `tools/make_reference.py` (new), `tests/reference_test.py` (new), `docs/reference/cpp-interface.md`, `docs/reference/javascript-interface.md` (both made), `include/groovespec/*.h`, `web/groovespec.mjs`, `jk-standards.yaml`,
`.jk/validations.yml`, `.github/workflows/ci.yml`.

**Produces:** `python3 tools/make_reference.py <page>` writes one page. `Fault` is what it raises, naming what is missing.

1. Tests, seen failing: a declaration with no comment is a fault that names it; private members, function bodies and forward declarations are not on the page; a mention of a section becomes a link, and one of a section that is not there is a fault; a
   character that Markdown would take is escaped.
2. The maker. A header gives a part of the page: what the comment at its top says, then each declaration with the comment above it.
3. It is run, and every fault mended by writing the comment in the header. Nothing changes but comments and the names of parameters that had none: the headers with their comments taken out are compared with those of `main`.
4. Both pages are read from start to end. What does not read well is mended in the header.
5. Both are in `jk-standards.yaml`. The test joins the `doc-discipline` token and its job in CI.

## Task 2 — Refusals, and what a declaration can say

**Files:** `tools/reference_examples.py` (new), `tools/make_reference.py`, `tests/reference_test.py`, `docs/reference/refusals.md`, `docs/reference/declaration.md` (both made).

**Consumes:** `Fault` and the page writer of task 1.

1. Tests, seen failing: a kind of refusal that `src/` gives and no example causes is a fault, and so is a member of `schema/capabilities.schema.json` with none; an example that gives another kind than its own is a fault; a member said to be of version N that
   version N - 1 accepts, or that N refuses, is a fault.
2. `reference_examples.py` has a small spec for each kind, and for each member of a declaration its version, what it means, what leaving it out means, a declaration without it and a spec that needs it.
3. The pages show each with what `groovespec check` prints. On the first the specs carry the markers of the guide.

## Task 3 — On the site, in place of the old tables, and the slice closed

**Files:** `web/site/pages.mjs`, `web/site/astro.config.mjs`, `web/site/chapters.mjs`, `web/site/test/*.mjs`, `tools/guide_specs.py`, `tools/check_documented.py`, `docs/library.md`, `docs/javascript.md`, `README.md`.

1. Tests, seen failing: the four pages are in the list under "Reference"; the boxes on the page of refusals are live, and one that is mended performs; a link from a chapter leads to the page on the site.
2. `guide_specs.py` reads the specs of these pages too, and the conformance run performs them.
3. The tables of names in `docs/library.md` and `docs/javascript.md` go, and each file says where they are now. `check_documented.py` looks for the names on the reference pages. Seen failing with a name taken off one.
4. Look at the four pages on a screen and at the width of a phone. Run every token. Evidence, boxes, rows, and commit.

## Coverage

| Done when | Task |
|---|---|
| A page for each interface | 1 |
| A page of refusals and one of declarations | 2 |
| All are generated, and each public name appears on one | 1, 2, 3 |
