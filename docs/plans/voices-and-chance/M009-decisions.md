---
class: gated
---

# M009 — decisions

Append-only. Every question asked while planning and executing M009, its answer,
and every choice made on the user's behalf.

## 2026-12-26 — planning M009

- **Decision:** one design covers the three slices — **Why:** what a draw depends on, what it changes and when it is made again are one question.
- **Q:** Is the design approved: a law silences hits and never adds any; each pulse has its own draw; laws act before builds, shifts and
  breaks; the first playing is the same with `repeat` as with `redraw`; and renaming a lane or a passage draws it anew? — **A:** Approve.
- **Q:** Should `keep` be able to apply to only some of a lane's hits, by an optional `in`? It goes beyond the ledger, and version 5 cannot gain it
  once released. — **A:** Add `in`, as recommended. S01 has a line for it in its definition of done, and `VC18` holds it.

## 2026-12-26 — planning M009/S01 to S03

These are choices made on the owner's behalf.

- **Decision:** `in` goes with `keep` alone, and may be a level of the meter as a voice's `in` may — **Why:** the question was about `keep`, and one word should
  mean one thing.
- **Decision:** until S03 a `law` in a passage stays unsupported by name — **Why:** S03 makes `again` required there, and nothing is released before it.
- **Decision:** a document without a `seed` is refused at its law, before the law's values are judged — **Why:** the design gives the place, and the order has to be one that both
  evaluators have.
- **Decision:** no planned pause — **Why:** no line of the definitions of done needs the owner. The demo is sent at the review gate.

## 2026-12-26 — executing M009/S01

- **Decision:** the period checked takes in which hits a law concerns — **Why:** the design says the period is the pattern's. An engine that plays a
  short loop needs to know at each step whether to draw, so an `in` that differs from one repeat to the next must count, as a voice does. What is drawn does not.
- **Decision:** until S02 and S03, a law with `voice`, `pitch` or `loop` is reserved, as one in a passage is — **Why:** unknown is not malformed, and nothing is released between.
- **Decision:** refused cases of version 3 and 4 are run again at version 5, as those of version 3 were at 4 — **Why:** the same check of the same promise. Two cases that hold
  a `law` are named for the version they belong to, since version 5 reads it.
- **Decision:** `groovespec needs` learns of laws in task 1 and not in task 2 — **Why:** it asks until nothing is missing, so without that it never ended.
- **Decision:** two cases use seed 9 and not 7, because the secret scanner takes a law's key for a credential when its digits are varied enough, as about one in eight are — **Why:** a key is no secret, but loosening the scanner is the owner's
  to decide. If it happens again, an exception for `"key"` in `conformance/` would be the lasting answer.

## 2026-12-26 — executing M009/S02

- **Decision:** a lane whose voices or steps a law draws gives no `voice` and no `pitch` of its hits, only the weights, and for steps the `pitchUnit` — **Why:** the design's example of a result shows
  no `voice`, and the draws do not repeat, so no list over a period could hold them.
- **Decision:** the weights in a result stand in the order they are counted, and those of 0 are left out — **Why:** the draw depends on the order of a lane's voices, which the result gives nowhere else.
  A tool that sorts the keys of an object loses it, and the language design says so.
- **Decision:** a law for voices or steps is refused as the statement for them would be (`voices`; `pitch`, `pitch-unit`, `pitch-range`) and then as `law` — **Why:** the approved design asks for both and
  gives no order; for `keep` the law already comes last.
- **Decision:** the JavaScript module still gives no voice or step of a hit, and its page says so for drawn ones — **Why:** it never gave them, for a statement either; adding them is new work that no
  slice holds. Before laws a page could read them from the result, and for a drawn voice it now cannot, so this may be wanted soon.

## 2026-12-26 — executing M009/S03

- **Decision:** `sounds` in a conformance case may be a list of windows, each with a `playing` — **Why:** a case about `redraw` must state two playings of one passage. The plan gives the case format to this
  task and does not say how.
- **Decision:** a law for a lane that its passage does not play has no effect, and the entries of that passage give no `playing` for it, but it is read, evaluated and checked as any other — **Why:** a
  `voice` statement for such a lane is treated so already.
- **Decision:** a law's `loop` is evaluated after its `in` and before the next law — **Why:** the design gives no order, and this one keeps to that of the statements.
- **Decision:** `loop` goes round before pulse 0 as it does after, where a draw without one is counted modulo 2^64 — **Why:** the design takes the pulse modulo the loop first, so the second rule is never reached.
- **Decision:** the programs and the JavaScript module are given the playing in this task, and the random specs their laws in passages, though the plan has them in the next — **Why:** their tests run over
  every case, and would have failed in between.
- **Decision:** one random spec in five is broken on purpose, where it was one in four, and wrong laws are rarer — **Why:** the check asks that a third of the specs perform and takes a new seed each time.
  Laws in passages brought it so near that it would now and then have failed by chance.
- **Decision:** the guide does not teach chance yet — **Why:** the guide's ledger has that as its own slice, M012/S02, which waits for this milestone. Commits of this milestone say in a trailer that the guide's
  chapters would come with its last slice. That was wrong, and this is what holds.
- **Decision:** three refusals say more: a chance and a length each show an example, and a law's unknown voice is named — **Why:** the reader who tried the pages met them and could not tell from
  `"loop": 2` what to write in its place.
- **Decision:** the demo is a new piece, `by-chance.json`, and the MIDI file with `repeat` is made from it by changing that word — **Why:** one piece to keep, and the test does the same.
