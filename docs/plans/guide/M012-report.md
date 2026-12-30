---
class: gated
---

# M012 — report: Anyone can learn the later steps

Written at the review gate of `/jk:auto`, from the ledger, git and the decisions file, on branch
`milestone/M012-later-paths` at `72d48d1`. The next step is a person reading it and choosing whether
to run `/jk:ship`.

## M012 — Anyone can learn the later steps

A reader who can write drums can give one drum several sounds, let a rhythm vary, and draw pitches
from a sieve, always knowing which of these a page is about and how to go back to drums alone.

**Demo:** A reader opens a drum spec from chapter 1, gives its hat an open sound, then lets it vary, and hears one passage
played twice, first with `repeat` and then with `redraw`.

Ledger: `docs/plans/guide/ledger.md`

### Slices

| Slice | Title | Rows | Status |
|---|---|---|---|
| M012/S01 | One drum, several sounds | GG46, GG47 | done |
| M012/S02 | Chance, and whether it repeats | GG48 | done |
| M012/S03 | A scale from a sieve, and a piece | GG49 | done |
| M012/S04 | A field that changes | GG87 | done |

### Definition of done

**M012/S01**

- [x] A reader can name a lane's sounds, choose between them by position and in turn, and tune a drum by a few steps
- [x] A chapter takes the instruments of the General MIDI drum map and their sounds, writes them as lanes, and maps them to MIDI notes
- [x] Each chapter starts from a drum spec it names, and a test shows that its first spec without the additions gives that spec's onsets
- [x] The page plays the voices of its own drums, and shows which one each hit has without relying on colour
- [x] Each chapter ends with an exercise, and its model answer passes

**M012/S02**

- [x] The path says at its start that it goes beyond a fixed drum rhythm, and links back to the drum path
- [x] One passage is played twice with `repeat` and twice with `redraw`, side by side on the grid, and a test shows that the two playings are equal in the first and differ in the second
- [x] A reader can say what `loop`, `again` and the seed each decide
- [x] Each chapter starts from a spec the reader has met, and ends with an exercise whose model answer passes

**M012/S03**

- [x] A reader can write a pitch sieve, choose from it, and move to other moduli in the next passage, and the page plays its pitches
- [x] What the chapters say of Xenakis cites a published source that has been read
- [x] The path ends with a whole piece, which the owner has heard and approved
- [x] Each chapter starts from a spec the reader has met, and ends with an exercise whose model answer passes

**M012/S04**

- [x] A reader can change the moduli of a sieve from a bar on within a passage, and say what happens to the notes chosen from it
- [x] A reader can move a chance over a span of bars, and give chances by lane and by section in a grid
- [x] The chapter ends with a whole piece written as densities, which the owner has heard and approved
- [x] It starts from a spec the reader has met, and ends with an exercise whose model answer passes

### Validation

Every token, run on the tree of the last commit of S04, before its evidence was added to it.

| Token | Result |
|---|---|
| `unit` | exit 0: 100% tests passed out of 365 |
| `asan` | exit 0: 100% tests passed out of 365 |
| `gcc` | exit 0: 100% tests passed out of 365 |
| `wasm` | exit 0: 100% tests passed out of 366 |
| `fixtures` | exit 0: tests/fixtures/euclid.json is up to date tests/fixtures/sieves.json is up to date |
| `schema` | exit 0: check_schema: 50 examples, 33 documents and 2267 cases checked |
| `format` | exit 0 |
| `conformance` | exit 0: run_conformance: 2267 cases passed, and 146 specs of the guide compare_command: 2470 cases agree |
| `examples` | exit 0: 100% tests passed out of 2 |
| `guide` | exit 0: ℹ pass 99 ℹ fail 0 |
| `random` | exit 0: compare_random: 12000 specs, 0 differ; 4655 performs, 2455 malformed, 1776 missing-capability, 1197 unknown-name, 875 invalid-argument, 430 passage-length, 389 unsupported, 182 circular-name, 41 period-too-long |
| `doc-discipline` | exit 0 |
| `references` | exit 0 |

CI has not run on these commits, and the branch has not been pushed.

### What a reader will notice

- Two new paths follow the first two. "One drum, several sounds" has chapters 14 and 15, and "Chance and sieves" has chapters 16 to 20. The second says at its start that it goes beyond a fixed drum rhythm, and links back to chapter 1.
- The page plays voices and steps, and then notes. A lane with an origin sounds as a plucked tone, with its length and its dynamic.
- The grid has a letter or a number under a mark where a lane has several sounds. In a lane of notes a mark is as high as its pitch, as wide as it is heard, and thicker where it is louder.
- Chapters 1 to 13 are as they were, and there is no new control on any page.
- Chapter 19 ends with the whole of *Two fields*, and chapter 20 with the whole of *Gathering*.

### To look at twice

- **Nobody but their writer has read the chapters.** That was agreed: the owner reads them now.
- **Nobody has heard the new sounds of the page.** Tests show that each starts at the right time, at the right pitch, and for as long as it should. Whether the drums' voices and the plucked tone sound well is for an ear. The two pieces were approved as a
  synthesizer played them, and the page plays them with its own sounds.
- ***Two fields* is there for now.** The owner wants a more interesting piece, and issue #36 asks for it.
- **A dynamic is seen as the thickness of a note, or the height of a drum's mark.** The design gave it no place in the grid.
- **An exercise with chance in it is compared for 64 whole notes** past its last change. Draws never come round, so two specs that first differ later than that would be called the same.
- **What chapters 18 and 20 say of Xenakis** rests on Besada (2022), paragraphs 5.8 and 5.14, and Gibson (2023). The passages were read before they were cited. The sieves of chapter 18 are ours and not his.
- **The first closing run of S02 was red.** A table had a column without a heading, which the check for people who use a screen reader found. It has one now.
- **The last commit of a slice was tested as a temporary commit** with the same content, since the check for drift looks only at commits.

### Traceability

- `fc11020` Plan M012: the design and the first slice — M012/S01
- `b0e59fd` M012/S01: The page plays voices and steps — M012/S01; GG46
- `1ccc11e` M012/S01: The grid shows and says each voice and step — M012/S01; GG46
- `9fba160` M012/S01: A later chapter builds on a spec the reader has met — M012/S01; GG47
- `9889dee` M012/S01: Chapter 14 gives a drum several sounds — M012/S01; GG46
- `e7ee92f` M012/S01: Chapter 15 takes General MIDI's drums to lanes and voices — M012/S01; GG46, GG47
- `fbbde99` Plan M012/S02: chance, and whether it repeats — M012/S02
- `462c39a` M012/S02: A path leads back, and draws are compared for long enough — M012/S02; GG48
- `9eefd5f` M012/S02: Chapter 16 lets a rhythm vary — M012/S02; GG48
- `c59b6a6` M012/S02: Chapter 17 says what repeats and what is drawn anew — M012/S02; GG48
- `0a282e0` Plan M012/S03: a scale from a sieve, and a piece — M012/S03
- `3758124` M012/S03: The page plays notes, for as long as they last — M012/S03; GG49
- `e39da97` M012/S03: A mark is as high as its note, and as wide — M012/S03; GG49
- `d0a0c02` M012/S03: Chapter 18 makes a scale from a sieve — M012/S03; GG49
- `d3de16f` M012/S03: Chapter 19 makes a piece in two fields — M012/S03; GG49
- `5a14541` Plan M012/S04: a field that changes — M012/S04
- `9c8d0e8` M012/S04: An exercise sees a change that comes late — M012/S04; GG87
- `72d48d1` M012/S04: Chapter 20 changes a field as it plays — M012/S04; GG87

**Untraced commits:** none.

## Decisions

The contents of `M012-decisions.md`.

### 2026-12-29 — planning M012/S01, M012/S02, M012/S03 and M012/S04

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

### 2026-12-29 — building M012/S01

- **Decision:** the page reads the names of a lane's voices from the text of the spec — **Why:** a performance gives the voice of each hit and not the lane's list, and the public JavaScript interface need not change for it.
- **Decision:** a voice for which General MIDI has no drum is the drum of its lane, lower or higher by its place in the list — **Why:** no two voices may sound alike, and a `floor` named before a `low` should be the lower.
- **Decision:** chapter 14 starts from the hat of chapter 5, and chapter 15 from the kick and hat of chapter 3 — **Why:** the design asks for specs the reader has met, and those two have a hat with room to open.
- **Decision:** the marker `piece` can also name a file of `examples/specs/` — **Why:** chapter 15 shows a spec that `midi-engine` runs, and the two must be one text.
- **Decision:** the table of notes in `midi-engine` stays as it is, without a floor tom or a muted triangle — **Why:** the chapter uses both to show `--note`, and the program is not part of this slice.

### 2026-12-29 — building M012/S02

- **Decision:** chapter 16 starts from the hat of chapter 3, and chapter 17 from the loop of chapter 4 — **Why:** the first plays every pulse, so that something can be left out, and the second already plays one passage twice.
- **Decision:** the passage that is played twice side by side is one bar long — **Why:** the grid shows three bars at the width of a chapter, so two playings of two bars would not both be seen.
- **Decision:** an exercise with a law is compared for 64 whole notes — **Why:** its draws never come round, and the bars compared before were too few to find a small difference in a chance.

### 2026-12-29 — building M012/S03

- **Decision:** a lane of notes with no `lengths` holds each note for a pulse — **Why:** the example engine does the same, and a tone that rang on would be cut off at a different time on each page.
- **Decision:** a louder mark is thicker in a lane of notes and taller in a lane of drums — **Why:** the design gave a dynamic no place in the grid, and a reader who changes one should see that something changed.
- **Decision:** a step and an origin are compared as the pitch that they make — **Why:** a line in semitones and the same line in quarter tones sound alike.
- **Decision:** chapter 18's sieves are in semitones, 5 and 4 and then 7 and 3, and not those of a piece by Xenakis — **Why:** a reader can find the notes on a piano, and nothing in the chapter has to be taken for his music.
- **Approval:** chapter 19 ends with `examples/pieces/two-fields.json`, unchanged. The owner heard it on 2026-12-27, in M010, and said "the demo sounds right". On 2026-12-29 the owner chose it for this chapter for now, and issue #36 asks for a more interesting piece later.

### 2026-12-29 — building M012/S04

- **Decision:** the bass of the first example has a loop of one bar, and turns after two — **Why:** the grid shows three bars at the width of a chapter, so the phrase is seen twice as it was and once as it is.
- **Decision:** a loop that turns, or whose chance moves, is compared past its last change — **Why:** an exercise would otherwise accept an answer without the change, when the change comes late.
- **Approval:** chapter 20 ends with `examples/pieces/gathering.json`, unchanged. The owner heard it on 2026-12-27, in M011, and answered "yes" when asked whether it sounds right.

### 2026-12-30 — shipping M012

- **Q:** A test of what is heard failed in one of two runs before the pull request, most likely because the machine held the page up. Make the check that it shares allow a gap only where the page was held up, run every check again, push, and merge if every check on GitHub passes? — **A:** Yes.
- **Decision:** every page in the tests writes down its pauses from its first sound on, and no test has to ask for it — **Why:** the failure was at the third sound, before a test could have asked.
