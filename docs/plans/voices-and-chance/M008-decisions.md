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

## 2026-12-25 — building M008/S02 task 2 and M008/S03

- **Decision:** `show` gives a voice the first character of its name that no voice before it took, or else the next free capital, and
  `?` when none is left — **Why:** the design asks for a letter for each voice and does not say which.
- **Decision:** a step is written under its hit with its sign, and a bar whose steps would touch has them as a list — **Why:** the plan
  says to use a list where a step takes more columns than there are.
- **Decision:** both ends of a tuned lane's range are compared with the engine's, and each that is beyond is told on its own, the low one
  first — **Why:** the design names one refusal, `pitch-range`, and a person needs both numbers to mend the spec.
- **Decision:** ranges are compared as numbers of steps, whatever the units — **Why:** an engine that lacks the unit is told so already, and
  a comparison in octaves would then compare what it cannot play.

## 2026-12-25 — building M008/S04 task 1

- **Decision:** a voice whose guessed drum another voice of the lane already has is not guessed, and the program asks for its `--note` —
  **Why:** two voices on one note would sound alike, which hides what the spec says.
- **Decision:** a lane with both voices and steps takes `--tuned LANE.VOICE=N`, each voice on a channel of its own — **Why:** the design
  does not cover a lane with both; one channel has one instrument, so two voices on it would be two notes of one drum.
- **Decision:** a tuned channel starts with General MIDI's Synth Drum — **Why:** without it a player that has no other sound uses a piano.
  A DAW plays the instrument it is given.
- **Decision:** `--note` for a tuned lane, and `--tuned` for one that is not, are refused with the option to use — **Why:** either would
  otherwise be silently ignored.

## 2026-12-25 — building M008/S04 task 2

- **Decision:** a small engine for drums alone, `examples/midi-engine/drums.cpp`, was added, and the first sections of `docs/library.md` show its
  code — **Why:** the page shows only code that is built and tested, and the example engine's code now has voices and steps in it.
- **Decision:** the first voice in a lane's list keeps the lane's note whatever it is called, as the design says, and a voice that would then
  have the same note is refused with both options named — **Why:** guessing the first by its name would change the approved design. A
  reader who listed `high` first found it surprising, so the owner is asked at the pause.

## 2026-12-26 — the pause at M008/S04 task 3

- **Q:** How should the demo, `two-sounds.mid`, be recorded? — **A:** Heard it, sounds right.
- **Q:** Are the pages all right: `docs/command.md`, `docs/library.md`, and Voices and Tuning in the README? — **A:** Pages are fine.
- **Q:** Should `midi-engine` choose the note of the first voice in a lane's list by the voice's name? — **A:** By name. This replaces
  the decision of S04 task 2 to keep the lane's note, and the design is changed to say so.
- **Decision:** the first voice still takes the lane's note where its name is no drum of General MIDI, and a `--note` for the lane still
  comes before the name — **Why:** a hat whose first voice is `shut` plays as it did, and what a person gives is not overridden.
- **Decision:** `closed` hat, `high` bongo and `open` conga are now known by name — **Why:** they were left out because the first voice
  had the lane's note, and without them `["open", "closed"]` would be refused.
- **Decision:** after the owner read the pages, one paragraph of `docs/command.md` was changed to give the new rule — **Why:** the answer
  above makes the old one wrong.

## 2026-12-26 — after M008 was merged, and before it is closed

- **Q:** The library page names a release without voices or tuning, and the readers of the pages found older rough edges. What is to be
  done? — **A:** "fix the docs and also sort out the older rough edges before we close this milestone".
- **Decision:** the library page and the example engine name `v4.0.0` — **Why:** each release so far has the number of the language version
  it brings. The tag has to be made on the commit that brings this to `main`, or the page names a release that is not there.
- **Decision:** only the words of a refusal change, and its kind, its place and its construct are what they were — **Why:** the language leaves
  the words to each reader, so neither the design, the cases nor the Python evaluator changes.
- **Decision:** `midi-engine` still plays two lanes on one note and a lane it cannot place, and says so — **Why:** both play today, and a refusal
  would break specs that work.
