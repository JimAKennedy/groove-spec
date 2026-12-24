---
class: gated
---

# M005 — decisions

Append-only. Every question asked while planning and executing M005, its answer,
and every choice made on the user's behalf.

## 2026-12-24 — planning M005/S01, M005/S02, M005/S03

- **Q:** How should `groovespec show` print a long piece: identical bars in a row merged, or
  every bar? — **A:** Merge repeated bars, and note how many times they are repeated, so that
  the reader can count easily.
- **Q:** How should the example engine lay out the MIDI file: one track per lane, or one drum
  track? — **A:** One track per lane.
- **Q:** Is the design for the command and the example engine approved? — **A:** Approved; build
  M005, and pause at S05 to listen to the three pieces.
- **Decision:** one design covers S01 to S03 — **Why:** S02 and S03 reuse what S01 makes, and
  what the three look like is one question to the owner.
- **Decision:** S04 and S05 are bounded and get no design — **Why:** S04 configures checks that exist, and
  S05 is written in a language that exists. `vision.md` has the rules for both.
- **Decision:** S02 to S05 are planned at their boundaries — **Why:** their plans name code that
  the slices before them write.
- **Deferred to M005/S05:** does the owner approve each of the three pieces by ear? It waits until
  the example engine can write them as MIDI files.
