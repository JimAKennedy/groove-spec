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

## 2026-12-24 — executing M004/S01

Calls made without asking, where the approved design left a detail open and an existing
rule of the language settled it.

- **Decision:** a stray key in `every` or `length` is refused at its own value — **Why:**
  §4.2 already says so of every object.
- **Decision:** a process of a reserved type is unsupported even where no meter is in
  force — **Why:** a reserved construct's content is not read.
- **Decision:** the missing meter is reported at the `bars` of `every`, whichever length is
  written first — **Why:** one place for one fault.
- **Decision:** a process has its capability checked even where it has no effect — **Why:**
  §4.1 does the same for an accent that meets no hit.

## 2026-12-24 — planning M004/S02

- **Decision:** the period checked against an engine's `maxPeriod` counts when each hit
  arrives or leaves, as well as the hits and their levels — **Why:** the approved design
  says the period is still the lane's own, but `euclid [4, 16]` repeats every 4 pulses, and an
  engine with 4 steps would hold its four hits as one and could not bring them in one at
  a time. It would accept the spec and play it wrong, which principle 10 rules out.
- **Decision:** an item of `span` of the wrong type is refused at that item, not at `span`
  — **Why:** §4.2 already says so of every array.

## 2026-12-24 — planning M004/S03

- **Decision:** a case may state the accent level at which each pulse sounds, and each
  evaluator can be asked for it — **Why:** the approved design moves accents with the hits,
  and without this no case could tell whether an evaluator does.
- **Decision:** a shift does not change the period checked against `maxPeriod` — **Why:**
  every hit moves alike, so the lane repeats after as many pulses as before.

## 2026-12-24 — adding M004/S04

- **From the user:** feedback from Poly's work on version 2, to be addressed in this
  milestone: "groove-spec also has a gap here: an engine can say whether it plays
  arrangements, but not how many passages it can hold."
- **Decision:** a fourth slice, after S03 — **Why:** it changes no process, so adding it to
  S03 would widen that slice.

## 2026-12-24 — planning M004/S04

- **Decision:** the slice limits entries as well as passages — **Why:** the feedback names
  passages. Poly's version 2 vision, which it comes from, says that a declaration can state
  neither passages nor entries, and proposes limits on both.
- **Decision:** a limit on an arrangement's length in time is left out — **Why:** neither
  the feedback nor that sentence of the vision asks for it. For the user to raise if Poly
  needs it.
- **Decision:** every passage counts, one that no entry names included — **Why:** §3.7
  evaluates and checks those as it does the others.
- **Decision:** an engine that performs no arrangement is not also told of the two limits —
  **Why:** §4.1 does the same for `accent` and its levels.

## 2026-12-24 — reviewing M004

- **From the user:** the ledger's note that M004 is held should say what the situation is:
  groove-spec and Poly are developed alongside one another, so some of what M004 delivers
  may not work with Poly yet. This replaces the earlier answer to leave the note as it is.
