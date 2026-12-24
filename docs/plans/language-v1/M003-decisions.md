---
class: gated
---

# M003 — decisions

Append-only. Every question asked while planning and executing M003, its answer,
and every choice made on the user's behalf.

## 2026-12-24 — planning M003/S01

- **Q:** After M002's review: should names have a maximum length? — **A:** 128
  characters, in the next slice, released as `v2.1.0`.
- **Q:** Should the limit also apply to documents marked `schemaVersion` 1? — **A:** Both
  versions.
- **Q:** Is the design approved: a lane, pattern, passage or meter level name over 128
  characters is refused as malformed, alone, where any other bad name is reported, as a
  fixed rule in the design document, the schema and both evaluators? — **A:** Approved.
- **Decision:** the slice is bounded, with its design in this file and the plan —
  **Why:** both readers and the schema already check every name in one place.
- **Decision:** no limit on how many problems `read` reports — **Why:** the design
  promises to report every reserved construct.
- **Decision:** no evaluator option — **Why:** two readers must not disagree about which
  documents are valid.

## 2026-12-24 — executing M003/S01

- **Decision:** the test `Arrangement.LongNamesAreCounted` lengthens a passage's name
  after reading, where it used to read a long one — **Why:** `read` now refuses such a
  document, but the work limit it tests is still reached by a document built in code.
- **Decision:** a document built in code is not checked for the length of its names —
  **Why:** it is not checked for the form of a name either; the rule is about reading.
