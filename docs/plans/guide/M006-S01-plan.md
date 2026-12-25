---
class: gated
---

# M006/S01 — plan: an excuse names the document it excuses

**Slice:** `M006/S01` in `docs/plans/guide/ledger.md`
**Design:** none; bounded. `vision.md` has the rule, under "Keeping it true".

## Task status

- [x] Task 1 — jk-standards 0.20.0 everywhere, with the rule on and seen failing

## Definition of Done

- [x] This repository uses the jk-standards release that has the rule, in CI, pre-commit and `skills-lock.json` alike, and turns it on
- [x] A change that affects two documents and excuses one by name fails for the other, seen by making it
- [x] The commits already on `main` are not affected

## Validation

| Token | Command |
|---|---|
| `format` | `pre-commit run --all-files` |
| `doc-discipline` | as `.jk/validations.yml` has it, with `GITHUB_BASE_REF=main`, on the commit |

The `jk-standards` on the path must be 0.20.0. The commit carries `Plan:`, `Slice:` and `Rows: GG18` trailers.

## Task 1 — jk-standards 0.20.0 everywhere, with the rule on and seen failing

**Files:** `.github/workflows/ci.yml`, `.pre-commit-config.yaml`, `skills-lock.json`, `jk-standards.yaml`,
`.github/docs-drift-map.yml`. **Closes:** GG18.

1. Run 0.20.0 over the repository as it is, since the release is stricter. Anything it finds is fixed first.
2. Move the three pins: the `pip install` in CI, the pre-commit `rev`, and the lock, by
   `jk-standards install-skills v0.20.0 --dest .claude/skills` and `install-commands`. Move the reusable secrets
   scan, which is from the same repository, to the commit the tag names.
3. Turn on `doc_drift.require_named_trailers`, and say the new form where the old one is explained. Plans that
   have run keep the text they ran with.
4. In a throwaway clone, a commit that changes `tools/groovespec/command.cpp`, which `docs/command.md` and the README
   both describe. See `doc-drift` fail with no excuse, with one that names no document, and for the README with one that
   names `docs/command.md`; and pass with both named.
5. Run every check on `main`, whose commits have excuses of the old form, with the new settings.
6. Both tokens, evidence, the definition of done ticked, the slice closed, commit.

## Coverage

All of the definition of done is task 1's: the first item by steps 2 and 3, the second by 4, the third by 5.
