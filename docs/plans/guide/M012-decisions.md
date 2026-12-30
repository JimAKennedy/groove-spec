---
class: gated
---

# M012 — decisions

## 2026-12-29 — planning M012/S01, M012/S02, M012/S03 and M012/S04

- **Q:** Is the design approved: two paths, chapters 14 to 19, and a page that plays voices, tuned drums and notes with no new controls? — **A:** "Approve, add version 7"
- **Decision:** version 7 is a slice of its own, M012/S04, with one chapter, 20, after the piece of chapter 19 — **Why:** the owner was told it would be a slice, and S01 to S03 keep what they promised.
- **Decision:** chapter 20 ends with `examples/pieces/gathering.json` — **Why:** it is written as densities, and the owner approved it by ear in M011, so the path still ends with a whole approved piece.
- **Q:** Which drum machine should chapter 15 work through? — **A:** "Use the GM drum map"
- **Decision:** the definition of done of S01 and row GG46 name the General MIDI drum map in place of "one drum machine" — **Why:** the owner's answer.
- **Decision:** the map is cited from Jeffrey Hass's *Introduction to Computer Music* — **Why:** it has the whole map and can be read by anyone. The page of the MIDI Association that was tried shows no table.
- **Q:** What should the piece in the last chapter be? — **A:** "Two fields for now, but let's raise a GH issue that we need a much more interesting piece of music really - which will require some investigation to get to"
- **Decision:** the issue is number 36 of the repository — **Why:** asked for in that answer.
- **Q:** When should the owner review? — **A:** At the end.
- **Decision:** S02, S03 and S04 are planned when the slice before each is done — **Why:** their first specs come from the chapters before them.

## 2026-12-29 — building M012/S01

- **Decision:** the page reads the names of a lane's voices from the text of the spec — **Why:** a performance gives the voice of each hit and not the lane's list, and the public JavaScript interface need not change for it.
- **Decision:** a voice for which General MIDI has no drum is the drum of its lane, lower or higher by its place in the list — **Why:** no two voices may sound alike, and a `floor` named before a `low` should be the lower.
- **Decision:** chapter 14 starts from the hat of chapter 5, and chapter 15 from the kick and hat of chapter 3 — **Why:** the design asks for specs the reader has met, and those two have a hat with room to open.
- **Decision:** the marker `piece` can also name a file of `examples/specs/` — **Why:** chapter 15 shows a spec that `midi-engine` runs, and the two must be one text.
- **Decision:** the table of notes in `midi-engine` stays as it is, without a floor tom or a muted triangle — **Why:** the chapter uses both to show `--note`, and the program is not part of this slice.

## 2026-12-29 — building M012/S02

- **Decision:** chapter 16 starts from the hat of chapter 3, and chapter 17 from the loop of chapter 4 — **Why:** the first plays every pulse, so that something can be left out, and the second already plays one passage twice.
- **Decision:** the passage that is played twice side by side is one bar long — **Why:** the grid shows three bars at the width of a chapter, so two playings of two bars would not both be seen.
- **Decision:** an exercise with a law is compared for 64 whole notes — **Why:** its draws never come round, and the bars compared before were too few to find a small difference in a chance.

## 2026-12-29 — building M012/S03

- **Decision:** a lane of notes with no `lengths` holds each note for a pulse — **Why:** the example engine does the same, and a tone that rang on would be cut off at a different time on each page.
- **Decision:** a louder mark is thicker in a lane of notes and taller in a lane of drums — **Why:** the design gave a dynamic no place in the grid, and a reader who changes one should see that something changed.
- **Decision:** a step and an origin are compared as the pitch that they make — **Why:** a line in semitones and the same line in quarter tones sound alike.
- **Decision:** chapter 18's sieves are in semitones, 5 and 4 and then 7 and 3, and not those of a piece by Xenakis — **Why:** a reader can find the notes on a piano, and nothing in the chapter has to be taken for his music.
- **Approval:** chapter 19 ends with `examples/pieces/two-fields.json`, unchanged. The owner heard it on 2026-12-27, in M010, and said "the demo sounds right". On 2026-12-29 the owner chose it for this chapter for now, and issue #36 asks for a more interesting piece later.

## 2026-12-29 — building M012/S04

- **Decision:** the bass of the first example has a loop of one bar, and turns after two — **Why:** the grid shows three bars at the width of a chapter, so the phrase is seen twice as it was and once as it is.
- **Decision:** a loop that turns, or whose chance moves, is compared past its last change — **Why:** an exercise would otherwise accept an answer without the change, when the change comes late.
- **Approval:** chapter 20 ends with `examples/pieces/gathering.json`, unchanged. The owner heard it on 2026-12-27, in M011, and answered "yes" when asked whether it sounds right.

## 2026-12-30 — shipping M012

- **Q:** A test of what is heard failed in one of two runs before the pull request, most likely because the machine held the page up. Make the check that it shares allow a gap only where the page was held up, run every check again, push, and merge if every check on GitHub passes? — **A:** Yes.
- **Decision:** every page in the tests writes down its pauses from its first sound on, and no test has to ask for it — **Why:** the failure was at the third sound, before a test could have asked.
