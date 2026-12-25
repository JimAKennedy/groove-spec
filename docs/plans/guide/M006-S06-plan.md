---
class: gated
---

# M006/S06 — plan: the guide is published

**Slice:** `M006/S06` in `docs/plans/guide/ledger.md`
**Design:** none: bounded. `M006-decisions.md` has the owner's answer on how it is proved before the merge.

## Task status

- [x] Task 1 — The site says what it describes, works under a path, and has a job that publishes it
- [ ] Task 2 — It is published once from this branch, and worked through

## Definition of Done

- [ ] The guide is public on GitHub Pages, and published again from `main` whenever its tests pass there, and not when they fail
- [ ] The page says which release it describes, or which release and later changes
- [ ] The README links to it
- [ ] The published page has been opened, and chapter 1 worked through on it

## Validation

| Token | Command |
|---|---|
| `format`, `doc-discipline`, `conformance`, `wasm`, `guide` | as `.jk/validations.yml` has them |

## Task 1 — Ready to publish, and private

**Files:** change `web/site/build.mjs`, `web/site/test/unit.mjs`, `web/site/test/page.mjs`, `tools/check_guide.py`, `.github/workflows/ci.yml`, `README.md`. **Closes:** GG33.

1. `describes(git)` turns what `git describe` prints into "v3.0.0" or "v3.0.0 and later changes", with the commit, for the foot of every page. With no release in sight the build stops and says to fetch the
   tags; CI fetches them. Tests over each form.
2. The site is tested under `/groove-spec/`, as GitHub Pages serves it, so that a link from the root fails.
3. In `ci.yml`: `guide` keeps the site it tested, on a push to `main`; `publish-guide` needs `ci-complete` and puts that same site on Pages. Only this job may write to Pages.
4. The README links to the guide and says how to serve it from a copy of the repository.

## Task 2 — Published once from this branch

**Stops first for the owner's go-ahead.** **Closes:** GG32.

1. Turn Pages on, published by Actions. Let `publish-guide` run for this branch too, and let the branch into the `github-pages` environment. Push.
2. Run `page.mjs`, `sound.mjs`, `anyone.mjs` and `looks.mjs` against the public address, with the walk through chapter 1 among them. The owner opens it once in Safari.
3. Take both permissions back, and push again: the tests pass and nothing is published.
4. That `main` publishes, and does not when a test fails, follows from `needs` and the condition. The first run on `main` comes with the merge, and `/jk:close` looks at it.
