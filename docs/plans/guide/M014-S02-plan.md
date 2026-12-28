---
class: gated
---

# M014/S02 — Every work we cite is the work we say it is

**Slice:** M014/S02 in `docs/plans/guide/ledger.md`

## Task status

- [x] Task 1 — A check that refuses an entry without a verdict, and a verdict for every work
- [x] Task 2 — The survey of other systems, checked at its sources and linked, and the slice closed

## Definition of Done

- [x] Every entry has been compared with the work itself, in the owner's stored copy wherever there is one: that it exists, its authors, title, year and place of publication, and that its subject can bear what it is cited for
- [x] Every entry records its verdict, the date, what was opened, and whether that was the work, a part of it or only a record of it
- [x] Every entry's link leads to the work or, where that cannot be opened, says what it leads to. The two dead links to Goldsmiths are replaced
- [x] No entry is cited as read that was not. One known through another work is cited as quoted there
- [x] Every system in the survey of §9 is linked, with its licence and description checked at its own source on a date given
- [x] No text or figure of a work, and no copy of one, is added to the repository

## Validation

| Token | Command |
|---|---|
| format | `pre-commit run --all-files` |
| doc-discipline | as in `.jk/validations.yml`, with `GITHUB_BASE_REF=main` |
| references | `python3 tools/check_references.py` |
| guide | `python3 tools/check_guide.py` |

## What an entry says

After what a work is cited for, an entry ends in one of these:

- `**Checked on <date>** against the whole work.`
- `**Checked on <date>** against part of the work:` and which part
- `**Checked on <date>** against a record of the work:` and whose record

A work that was not opened has `*As quoted in*` instead, with a link to an entry that was checked. Anything a reader must know to
find the work, such as a link that refuses scripts or a record that gives another year, follows in plain words.

The check is of the work and its subject. Whether each claim is on the page it is cited from is M014/S03.

## Task 1 — A check that refuses an entry without a verdict, and a verdict for every work

**Consumes:** the page and the copies of M014/S01. **Produces:** the token `references`, which S04 extends.
**Files:** `tools/check_references.py` (new), `.github/workflows/ci.yml`, `docs/references.md`, `docs/plans/guide/M014-downloads.md`,
`web/site/test/page.mjs`, `.github/docs-drift-map.yml`.

1. Write the check. It reads `docs/references.md` alone and uses no network. It refuses an entry with no verdict, with "Not yet
   checked", with a date that is no date or is still to come, with no link unless it is quoted, one that is quoted from a work that
   has no entry or was not itself checked, two verdicts, and a part or a record that is not named.
2. Run it. It fails on every entry that S01 left unchecked.
3. Compare each entry with its copy: title page, authors, year and place. Compare it with a record from another hand too, from
   Crossref, DataCite, Zenodo or the Internet Archive, where there is one. Look in the copy for the subject it is cited for.
4. Open every link. Name in the entry each one that does not lead a script to the work.
5. Write the verdicts, and mend what differs.
6. Put one fault of each kind into a copy of the page, and see the check refuse each.
7. Run the check in CI in the job `doc-discipline`. The site's test no longer allows "Not yet checked".
8. Evidence: each file with its SHA-256, what was compared and what was mended. Run the tokens and commit.

## Task 2 — The survey of other systems, checked at its sources and linked

**Consumes:** the works checked in Task 1. **Files:** `docs/language-design.md`, the ledger, this plan and the evidence.

1. Open the source of each system: its licence file and its own description of what the row claims.
2. Give each row its link, and mend what the source does not say. The survey gets the new date.
3. "Nobody has formalized" and "novel" become what the survey found.
4. Evidence: each source opened, and what was mended. Tick the boxes and rows, set the slice `done`, run the tokens and commit.
