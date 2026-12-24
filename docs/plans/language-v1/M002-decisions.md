---
class: gated
---

# M002 — decisions

Append-only. Every question asked while planning and executing M002, its answer,
and every choice made on the user's behalf.

## 2026-12-23 — planning M002/S01, M002/S02, M002/S03

- **Q:** The vision (decision 8) says meter and arrangement are built after Poly
  performs version 1, but the ledger makes M002 depend only on M001. Should M002 go
  ahead now? — **A:** Poly first. The run stops, and the next work is a ledger in
  Poly's repository for performing version 1 specs.
- **Q:** How should a meter's levels be written, and how does a lane's accent refer
  to them? — **A:** Named levels. An accent says
  `[{"meter": "bar"}, {"meter": "half"}]`. A level named `bar` is required and
  defines the bar's length, so a hypermeter level can sit above it.
- **Q:** When a document has an arrangement, where are the `play` statements
  written? — **A:** Only inside passages. A document has either top-level
  statements, or passages and an arrangement. A lane a passage does not list is
  silent in it.
- **Q:** How is a passage's length given in the arrangement? — **A:** In bars, or in
  a named lane's pulses: `{"bars": 8}` or `{"pulses": 40, "of": "b1"}`.

**Deferred** until M002 resumes, at the boundary before S01's design is approved:

- Cases `newer-version` and `newer-version-before-stray-key` expect `schemaVersion`
  2 to be refused, which contradicts M002 adding version 2. Proposed: both move to
  version 3.
- How a result gives each hit's accent level while every version 1 case stays
  unchanged. Proposed: `accented` stays, and a list beside it gives each accented
  hit's level.
- The rest of the vision's open questions on passages. Proposed: no repeat count,
  since a passage can be named again; pattern names shared by the whole document; a
  lane's pulse the same in every passage; `section` stays reserved.

## 2026-12-23 — planning M002/S01, M002/S02, M002/S03, resumed

Poly's M001 is done, so the hold is over. The three deferred points are settled here.

- **Q:** When a document has an arrangement, what should a performance contain? —
  **A:** Loops plus starts: each passage once, as repeating lanes, then the order with
  each start and length in whole notes. A library function gives each hit's time.
- **Q:** Accept the three deferred points as proposed? — **A:** All three. The
  `newer-version` cases move to version 3; results keep `accented` and may add
  `levels`; passages have no repeat count, share pattern names and keep each lane's
  pulse, and `section` stays reserved.
- **Q:** How should an engine say what it supports from version 2? — **A:** A version 2
  declaration with `accentLevels` and `arrangement`. The second is an addition to S03,
  so the slice gains a row and a definition-of-done line.
- **Q:** Are the three designs approved? — **A:** All three.
- **Decision:** all three slices are architectural — **Why:** each changes the language
  and what both evaluators return.
- **Decision:** S02 and S03 are planned at their boundaries — **Why:** their plans name
  code that the slice before them writes, and nothing is left to ask.
- **Decision:** the Python evaluator is changed by someone who has not seen the C++ —
  **Why:** that is what makes the two agreeing mean something, as in M001.

## 2026-12-23 — executing M002/S02 and M002/S03

Calls made without asking, where the approved designs left a detail open and an existing
rule of the language settled it.

- **Decision:** the rule on `bar` is judged as soon as that level is evaluated, before
  the levels after it — **Why:** evaluation reports the first problem met.
- **Decision:** a document with the wrong set of `statements`, `passages` and
  `arrangement` is refused at the root, and an entry with the wrong set of length keys at
  the entry — **Why:** a missing key is already the fault of the object that lacks it.
- **Decision:** `bars` with no meter in force is judged once the entry's values are read
  — **Why:** it depends on which passage the entry names, which may be written second.
- **Decision:** `maxLanes` is compared with the lanes declared, as before, however few
  each passage plays — **Why:** §4.1 already counts declared lanes.
- **Decision:** a time beyond 64 bits is `period-too-long` with `needs` 0, and an entry
  with more hits than the work limit is refused by the C++ function that lists them —
  **Why:** a short document can ask for an arrangement that lasts for ever.
- **Decision:** a passage that no entry names has its capabilities checked too — **Why:**
  the design says each passage is checked, and an unused named pattern is evaluated.
