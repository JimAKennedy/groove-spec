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
