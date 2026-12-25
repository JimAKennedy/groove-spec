---
class: gated
---

# M008 — decisions

Append-only. Every question asked while planning and executing M008, its answer,
and every choice made on the user's behalf.

## 2026-12-25 — assessment

- **Q:** Are the four milestones and their order right? — **A:** "I'll go with your recommendations": yes.
- **Q:** Must a random choice in a passage say whether it repeats or redraws, or should leaving it out mean `repeat`? — **A:**
  It must say, as recommended.
- **Q:** Does M008 run beside the guide's M006? — **A:** Yes, as recommended.
- **Decision:** each milestone has a schema version of its own, 4 to 7 — **Why:** a released version cannot gain constructs, since
  its readers would call them malformed.
- **Decision:** the chapters of the later paths are a milestone of the guide's ledger, M012 — **Why:** a milestone lands on one
  branch, and the language would otherwise wait for the guide's page.

## 2026-12-25 — planning M008

- **Decision:** one design covers the four slices — **Why:** S03 and S04 reuse what S02 settles.
- **Decision:** `comment` in place of the vision's "notes" — **Why:** in a language for music, notes are something else.
- **Q:** Is the design approved, with its three choices: a lane that nothing chooses for plays its first voice, a silenced hit
  still takes its turn in a cycle, and text is called `comment`? — **A:** Approved.

## 2026-12-25 — planning M008/S01 to S04

Nothing was asked: the design is approved, and the code raised no question that it leaves open. These are choices made on the owner's behalf.

- **Decision:** a `title` or `comment` may be an empty string — **Why:** it plays nothing either way, so there is nothing to refuse.
- **Decision:** a choosing statement on a lane that its passage does not play is still evaluated, and still asks an engine for what
  it uses — **Why:** a process on such a lane already does, and a wrong name should not hide.
- **Decision:** a lane whose choice makes its period too long is refused at the choosing statement — **Why:** that is the statement to change.
- **Decision:** the hits that the JavaScript module lists do not say their voice yet, though its result does, and
  `docs/javascript.md` says so — **Why:** the page that needs it is M012's, in the guide's ledger.
- **Decision:** the empty branch of the guide's M007 stays as it is — **Why:** it holds no commit of its own.
- **Deferred:** whether the demo sounds right, and whether the pages put drums first, wait at `M008/S04` task 3 — **Why:** only the owner can say.

## 2026-12-25 — building M008/S02

- **Decision:** `else` beside `cycle` is malformed, at the value of `voice` — **Why:** the design says a choice has either `cycle`, or
  `where` and `else`; an `else` that nothing can reach would be a mistake worth telling.
- **Decision:** a voice's `lane` is judged before its other values, wherever it is written — **Why:** which names are voices depends on
  the lane, as what a process holds depends on its `type`.
- **Decision:** `needs` learnt to ask for voices in task 1, and not in task 2 as planned — **Why:** a test holds it to every case, and
  the cases with voices came in task 1.
