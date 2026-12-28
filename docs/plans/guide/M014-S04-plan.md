---
class: gated
---

# M014/S04 — It stays that way

**Slice:** M014/S04 in `docs/plans/guide/ledger.md`

## Task status

- [x] Task 1 — A check of the citations that jk-standards cannot see
- [ ] Task 2 — A weekly report of the links that have died
- [ ] Task 3 — Drift rules that tie the studies to the references
- [ ] Task 4 — A page on how to cite a work, and the slice closed

## Definition of Done

- [ ] CI refuses a work named in a document, a spec, a case or a comment that has no entry, an entry without a verdict, and an entry that nothing cites, and each has been seen to fail
- [ ] That check uses no network, and an exception to it carries its reason in the same place
- [ ] Each week a report says which links no longer lead to a page, telling a site that refuses scripts from a page that is gone. It blocks nothing
- [ ] The drift map ties the references to the examples and cases that cite them, so that a new study cannot arrive without its sources
- [ ] A page says how to add a citation and what counts as having checked it

## Validation

Tokens `format`, `doc-discipline`, `references` and `guide`, each as in `.jk/validations.yml`, with `GITHUB_BASE_REF=main` for
`doc-discipline`. The other tokens run too where a task touches what they cover.

## What a citation looks like

The tree names works in one way: a surname, then a year, as in `Besada (2022)`, `Exarchos and Jones 2011` or `[Gibson, 2023](…)`. The check looks for
that, and for the address of a paper: a DOI, a Handle, or a page of arXiv, Zenodo, JSTOR, the Internet Archive, Academia or ISMIR. It reads every file that git tracks
but the dated records of `docs/plans/`, the changelog, the fixtures and what other projects wrote.

It cannot see a work that is named without its year. The page of Task 4 says so.

## Task 1 — A check of the citations that jk-standards cannot see

**Files:** `tools/check_references.py`, new `tests/references_test.py`, `.jk/validations.yml`, `.github/workflows/ci.yml`, and whatever the check finds.

**Produces:** `faults(files, today)`, where `files` maps a path to its text and holds the page itself. It yields `(place, reason)`.

1. Write the tests in `tests/references_test.py`, with `unittest` and small made-up trees. Each fault once: a work named with no entry, in Markdown, in JSON, in a C++
   comment and in a Python one; the address of a paper that no entry has; a Markdown page that names a work and does not link to its entry; a case whose `source` names no entry; an entry
   without a verdict; an entry that nothing cites; an entry "cited for" something on a page that does not cite it; an exception without a reason. And what must pass: a surname with
   accents or without, two authors, a publisher's town before the year where the author stands in the same paragraph, a date, and an exception with its reason. Run them and see them fail.
2. Write the check. An exception is `reference-ok: <reason>` in the same paragraph, or in the same string of a JSON file.
3. Run it on the tree. Mend what it finds.
4. Break the tree itself once for each of the three faults in the definition of done, see the token fail, and put it back.
5. The token and CI's step run the tests and the check. Evidence and commit.

## Task 2 — A weekly report of the links that have died

**Files:** new `tools/report_links.py`, `tests/references_test.py`, new `.github/workflows/links.yml`.

1. Write the tests against a server on this machine that answers 200, 301 to 200, 404, 410, 403, 429 and 500, or never, and a `gh` that writes down what it was asked. Run them and see them fail.
2. Write the report. It takes the links of the living Markdown pages and of the JSON files, asks for each in turn from each site and from several sites at once, and sorts them:
   **gone** (404, 410, or no such host), **no answer** (5xx, a timeout or a broken connection, three times with a pause between), and **refuses scripts** (401, 403, 405, 406, 418, 429, 451, 999).
   Only the first two count as dead. A line says since when, which is read from the issue of the week before.
3. With `--issue` it opens one GitHub issue by a fixed title when a link is dead, writes over its text each week, and closes it when all are well. Without it, it prints.
   It exits 0 whatever it finds, and 1 only when it could not do its work.
4. The workflow runs weekly and by hand, with `issues: write` and nothing else but reading. No other job waits for it.
5. Run it by hand on this tree, on a link that is dead and on one that answers 403. Evidence and commit.

## Task 3 — Drift rules that tie the studies to the references

**Files:** `.github/docs-drift-map.yml`.

1. In a throwaway worktree, commit a new study without touching the references, and see `doc-drift` pass. That is the hole.
2. Add rules: the specs of the three collections made from published works, and the cases that have a `source`, to `docs/references.md`.
3. Do the same again and see it refused, and with the entry or a `Docs-Not-Affected:` line see it pass. Evidence and commit.

## Task 4 — A page on how to cite a work, and the slice closed

**Files:** new `docs/citing.md`, `docs/references.md`, `README.md`, `.github/docs-drift-map.yml`, the ledger.

1. Write the page: when a source is needed, how an entry is written, the three verdicts and what each means, a work known only through another, a remark that is ours, what the
   checks find and what they cannot, exceptions, and what to do when the weekly report finds a dead link.
2. The references page and the README link to it, and the drift map ties it to the two programs.
3. Tick the boxes and rows, set the slice `done`, run every token and commit.
