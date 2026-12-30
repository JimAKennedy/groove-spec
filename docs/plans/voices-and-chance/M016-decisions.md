---
class: gated
---

# M016 — decisions

Append-only. Every question asked while planning and executing M016, its answer,
and every choice made on the owner's behalf.

## 2026-12-30 — planning M016

- **Q:** Is the design of version 8 approved: `length`, and `times` as entries written out, with `maxEntries` counting sections, no greatest `times` in the language, and a problem reported at the entry as written? — **A:** Approve, as recommended ("those answers are good").
- **Q:** Where does the guide teach `length`, when a test keeps drum chapters to version 3? — **A:** In chapter 4, as recommended. The test then refuses voices, chance and pitch there, and not a version. Chapter 20 teaches `times`.
- **Q:** The engine also made the 20 ancient Greek and Byzantine MIDI files. Are they made again too? — **A:** All 36, as recommended.
- **Q:** (asked by the owner) "I think for these, the midi engine should shrink the last bar to match the passage end perfectly, and if this isn't possible should pad with the smallest rest so that a valid bar that is slightly larger than required by the passage can be used. Can you check this makes sense and also add to the design" — **A:** It does, and it is in the design. One entry of all there are would need it, the second of *Akea*.
- **Decision:** notes after a rest are later by its length, and the definition of done of S01 now says so — **Why:** it said that no note changes its time, which a rest cannot keep.
- **Q:** Is 43/64 with a rest of 15 ms right for *Akea*, or 11/16? — **A:** Neither. The rest is written in the spec, as one more pulse of 1/12, with the pattern `{"complement": {"residue": [45, [44]]}}` in step with the length. "I think the fact the whole remainder of the arrangement moves out by the amount required by the rest is fine."
- **Decision:** the engine still makes a bar and a rest for any other spec that needs them — **Why:** the owner asked for that first, and nothing in the answer about *Akea* takes it back.
- **Decision:** bars go down to 1/64 — **Why:** a DAW may offer nothing finer.
- **Deferred:** whether the sections of *Achorripsis* are found by bar and by marker in Cubase waits at `M016/S01` task 3 — **Why:** only the owner can say.

## 2026-12-30 — building M016/S01

- **Decision:** the options of each MIDI file are a table in `check_files.py`, and not read from the READMEs as the plan had it — **Why:** a README says some of them in a sentence, such as "36 upwards, four apart from lane to lane". The table made every file as it was, but for bars, markers and the rest in *Akea*.
- **Decision:** the README's options for 12 now give a note for each voice — **Why:** with one for each lane the engine asks for more, so the file could not be made again as written.
- **Decision:** a spec that loops is written as before, though it may be cut within a bar — **Why:** it has no entry that ends, and nothing follows it.
- **Q:** (asked at the pause of `M016/S01`) Are the sections of *Achorripsis* found by bar and by marker in Cubase? — **A:** Yes, once *Ignore Master Track Events on Merge* was off. Its first import kept the project's 4/4, so sections fell in the middle of bars. In the second, sections 2, 3 and 4 start at bars 8, 15 and 22, each at its marker.
- **Q:** (asked by the owner) "We may need to note this somewhere in the guide so that users are aware that DAW specifics relating to MIDI file import / merge need taking into account." — **A:** It is in chapter 8, where the guide first says to take a file to a DAW, and `docs/command.md` links to it.

## 2026-12-30 — building M016/S02

- **Decision:** the page that draws a grid is mended in task 1 and not in task 2 — **Why:** its tests run over every case, so task 1 could not end green without it.
- **Decision:** the programs go on saying "entry 3" for the third section, and count an entry with `times` as that many — **Why:** a spec that writes its entries out is then told the same, byte for byte, and `docs/command.md` says so.
- **Decision:** a row beside a `times` that is too great for the library is `malformed`, and not `too-much-work` — **Why:** it is judged while reading, before anything is evaluated, and no row is so long.
- **Decision:** a drum chapter may show no `then` and no `moduli` either — **Why:** the version kept them out before, and they belong to the path on chance and sieves.
- **Decision:** the refused example of chapter 4 gives its length as `"15/16"`, and no longer as 15 pulses of the kick — **Why:** the message counts in whole notes, so a reader can now find in it what they wrote.

## 2026-12-30 — at the review gate

- **Q:** (asked by the owner) "Can you recreate all the Xenakis studies groovespec json files ... I want to see the new times syntax so that the json files are cleaner" — **A:** The eleven that measured a section in a lane's pulses now give its `length`, and are version 8. Their performances and MIDI files are the same. `times` is in 02 alone, since no other study plays one passage twice running.
- **Decision:** a walk's length is left unreduced, as in `"37/16"` — **Why:** the number on top is then the count of its notes, which the pulses gave before.
- **Decision:** 05, 06, 11 and 12 are as they were, in version 7 — **Why:** 06 counts in whole bars and the others have no arrangement, so version 8 would change nothing in them but which engines can read them.
- **Q:** (asked by the owner) "What about akea? ... Would be good to use it as a test that we can deal with odd leftover segment challenges" — **A:** The study keeps its written rest. A new test takes that rest out, which leaves the 2/3 of a whole note that the study had, and tries every other number of triplet eighths that ends in the fourth bar too. The bars and rests it expects are worked out by hand.
