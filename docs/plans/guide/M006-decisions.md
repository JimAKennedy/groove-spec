---
class: gated
---

# M006 — decisions

Append-only. Every question asked while planning and executing M006, its answer,
and every choice made on the user's behalf.

## 2026-12-24 — planning M006/S02

- **Q:** Is the design for the JavaScript interface approved, and is an explicit `close()` all right? — **A:** Start the plan. The
  recommendation, an explicit `close()`, stood without a change.
- **Decision:** S02 before S01 — **Why:** S01 waits for a jk-standards release that has issue 154 there, and S02 does not depend on it.
- **Decision:** two names beyond the draft that was approved, `piece.performance` and `piece.lanes` — **Why:** the draft gave the result only as text,
  and a JavaScript object does not keep the order of lanes that are named with numbers.
- **Decision:** the comparison with Python runs in Chrome too, over every case, and fails where there is no Chrome — **Why:** the definition of
  done says it works in a page, and a test that can be skipped does not show that.

## 2026-12-24 — planning and executing M006/S01

- **Q:** (the owner) Plan and build M006/S01 now. — **A:** Done ahead of S02, whose order was decided before jk-standards v0.20.0
  was published that evening.
- **Decision:** the secrets scan, a workflow of jk-standards, moves to v0.20.0 as well — **Why:** one version of it in this repository
  is easier to follow than two.
- **Decision:** plans that have run keep the old form of the excuse in their text — **Why:** they record what was done.
- **Left out:** 0.20.0 can check a single file such as the README for claims and counts. It is not part of this slice.
