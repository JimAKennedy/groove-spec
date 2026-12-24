---
class: gated
---

# M004 — decisions

Append-only. Every question asked while planning and executing M004, its answer,
and every choice made on the user's behalf.

## 2026-12-24 — planning M004/S01

- **Q:** M004 is held until Poly performs version 2 specs, and Poly does not yet perform
  arrangements or more than one accent level. Keep the hold or lift it? — **A:** Leave the
  note as it is; the user will report when Poly completely supports version 2. Merge the
  ledger and move to the next milestone.
- **Decision:** the design of S01 is written now — **Why:** M004 is the next milestone,
  and a design commits no code.
- **Decision:** the slice is architectural — **Why:** it changes the language and what both
  evaluators return.

## 2026-12-24 — planning M004/S01, M004/S02, M004/S03

- **Q:** In what order do a lane's hits arrive when a pattern builds up, and leave in
  reverse when it thins out? — **A:** Earliest first.
- **Q:** Does a phase shift move in whole-pulse jumps or slide smoothly? — **A:**
  Whole-pulse jumps, at the start of a bar.
- **Q:** Are the three designs approved, with bars counting from the start of the passage
  each time it plays, and is M004 built now, before Poly plays arrangements and multiple
  accent levels? — **A:** Approved; build all now. If Poly later exposes a flaw in
  passages, some of M004 may need rework.
- **Decision:** the ledger's note that M004 is held stays as written — **Why:** the user
  asked for that; the answer above is what lets the work start.
- **Decision:** S02 and S03 are planned at their boundaries — **Why:** their plans name
  code that the slice before them writes, and nothing is left to ask.
- **Decision:** the Python evaluator is changed by someone who has not seen the C++ —
  **Why:** that is what makes the two agreeing mean something, as in M001 to M003.
