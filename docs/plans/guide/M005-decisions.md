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

## 2026-12-24 — executing M005/S01, M005/S02

Calls made without asking, where the approved design left a detail open.

- **Decision:** a declaration that is itself wrong is exit code 2, not 1 — **Why:** the spec has not been
  judged, so nothing can be said of it.
- **Decision:** `--bars` is refused for a spec with no meter and `--whole-notes` for one with a meter — **Why:**
  either would otherwise count something other than what it is called.
- **Decision:** in a piece where only some entries have a meter, a range counts bars and, in the entries
  without one, whole notes — **Why:** each heading says which it is, and a piece needs one count.
- **Decision:** a range that ends after the piece does is cut to it, and one that starts after it is refused —
  **Why:** the first still shows what was asked for.
- **Q:** (the owner, while S01 was being built) Raise issues against jk-standards for any gaps identified. —
  **A:** Three raised in that repository: an excuse should be able to name its document; a document root that is a file or
  does not exist is ignored in silence; a slice cannot record that it waits for something outside its ledger.

## 2026-12-24 — executing M005/S03

- **Decision:** the engine refuses, in its own words, a piece longer than 65,536 whole notes, times finer than
  1/2^31 of one, and more than 2^20 pulses of a lane in an entry — **Why:** a MIDI file has a greatest length, and
  playing live visits every pulse. A declaration cannot say any of these.
- **Decision:** `--bars` and `--whole-notes` are refused for a spec with an arrangement — **Why:** it has a length of
  its own, and ignoring the option would hide that.
- **Decision:** a note rings for a thirty-second, or until the lane's next one — **Why:** a drum has no length, and MIDI
  needs one.

## 2026-12-24 — executing M005/S04

- **Decision:** two pages, `docs/command.md` and `docs/library.md`, beside the README — **Why:** the README teaches the
  language, and one page for each reader keeps it to that. The guide of M006 and M007 builds on both.
- **Decision:** the README says that Poly was the first engine, and nothing of what it can play — **Why:** nothing here
  could tell when a sentence about another repository goes stale.
- **Decision:** the README is in the drift map and its blocks are generated, and claims and counts are not checked in
  it — **Why:** jk-standards takes only a directory as a document root. One of the issues raised there asks for this.
- **Decision:** the example engine fetches the library by its release, as another project would, with this repository's
  copy set in its place — **Why:** the build instructions shown to readers are then the ones that run.

## 2026-12-24 — executing M005/S05

- **Q:** (deferred from planning) Does the owner approve each of the three pieces, by ear? — **A:** Yes. "The hi-hat needs
  to be a bit louder in each case, but everything else sounds fine. Tempo is good, phasing sounds good. The club lacking
  variation in the 16 bar drop is totally fine."
- **Decision:** the hat was raised by about 4 dB in the drum sounds of the recordings, and the pieces were not changed — **Why:** a
  spec has accents and no volume, so how loud a drum is belongs to whatever plays it. The recordings and the script
  that makes them are not in the repository. The example engine's MIDI is unchanged.
- **For M006/S03:** the guide's own drums need a hat as clear as this, and good tempos to open the pieces at are 112 for
  phasing, 126 for the club track and 108 for polymetric, in quarter notes a minute.
- **Decision:** the specs in `examples/` go through both comparisons with Python, beside the conformance cases — **Why:** a piece
  that a chapter teaches must mean the same to both evaluators, for as long as it is there.
