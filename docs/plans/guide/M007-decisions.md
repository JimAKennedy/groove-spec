---
class: gated
---

# M007 — decisions

Append-only. What was asked, answered and chosen while M007 was planned and built.

## 2026-12-28 — planning M007/S01, S02 and S03

- **Q:** Is the design approved: chapters 9 to 11 build the three approved pieces a section at a time, chapters 12 and 13 are a second path with their text moved out of `docs/library.md` and `docs/javascript.md`, and four
  reference pages are generated? — **A:** Approve, as recommended.
- **Q:** Chapter 12 names a release to fetch, and `v4.0.0` is too old for the later parts of the example engine. Tag a new one? — **A:** Tag `v7.0.0` now, as recommended.
- **Q:** The sound test of a tempo that changes can fail when a machine on GitHub stalls. Mend it in M007? — **A:** Add it to S01, as recommended.
- **Q:** When does the owner read the chapters? — **A:** All at the end, as recommended.
- **Decision:** `v7.0.0` is on `main` as M015 left it — **Why:** its checks had passed there. The example engine was then built from the release as another project would fetch it, and plays.
- **Decision:** the three pieces do not change, so the owner need not hear them again — **Why:** they were approved by ear on 2026-12-24. If one has to change, the work stops.
- **Decision:** the reference pages are in `docs/reference/`, and not in `docs/guide/` as the ledger said — **Why:** what is in `docs/guide/` is a chapter with a number and a path.
- **Decision:** S02 and S03 are planned at their boundaries — **Why:** their plans name text and code that the slices before them write.

## 2026-12-28 — executing M007/S01

- **Decision:** `stratum` is left out of the specs of the sections, and explained in a sentence at the whole piece. **Why:** no chapter teaches it, and it changes no hit
- **Decision:** the test that a box opens with its chapter's tempo came with chapter 9. **Why:** until then no chapter had a tempo to test
- **Decision:** a name in the first column of a table is not broken on a phone. **Why:** the plan of a piece could not be read there otherwise
- **Decision:** the conga of `club.json` has an accent on a pulse where it has no hit. It stays, and chapter 10 says that it does nothing. **Why:** a changed piece would have to be heard again

## 2026-12-28 — executing M007/S02

- **Decision:** `docs/library.md` keeps a part on Python, though chapter 13 has one. **Why:** only it says how a law and a redraw are asked for, which drums do not need
- **Decision:** a change that maps a new document to a file that this branch had changed already is tested on a temporary commit. **Why:** the drift check looks at commits, and not at what is about to be one

## 2026-12-28 — executing M007/S03

- **Decision:** three parameters in `capabilities.h` that had no names got them. **Why:** the page shows the declaration, and a comment cannot speak of what has no name
- **Decision:** the specs on the page of declarations are not live. **Why:** a box has no engine to be refused by, so each would play
- **Decision:** the two refusals that come from the library's `Limits` are not put to the Python evaluator. **Why:** it has no limits, and plays them slowly. Chapter 13 now says so
- **Decision:** the tables of names in `docs/library.md` and `docs/javascript.md` are gone, and `check_documented.py` looks on the new pages. **Why:** a second list by hand would go out of date
