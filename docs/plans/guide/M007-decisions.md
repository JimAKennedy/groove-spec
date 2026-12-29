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
