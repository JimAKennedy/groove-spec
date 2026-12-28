---
class: gated
---

# M013 — decisions

Append-only. Every question asked while planning and executing M013, its answer,
and every choice made on the owner's behalf.

## 2026-12-27 — planning M013

- **Decision:** one design covers both slices, and was put to the owner with mock-ups made from `gathering.json`, `club.json` and the First Delphic Hymn as modes — **Why:** how a page looks is better judged than described.
- **Q:** Which hits does the page draw, where one playing of a passage differs from another: every playing that differs, the first playing, or the rule alone with its uncertain hits hollow? — **A:** Every different playing, as recommended. One passage was shown drawn in all three ways.
- **Q:** How is each lane's rule written: in words, as in the JSON, or both? — **A:** In words, as recommended.
- **Q:** Are the design and the look of the mock-ups approved, so that both slices can be built? — **A:** Approve.
- **Decision:** `--seed` is taken, and `--engine` and `--bars` are not — **Why:** a seed changes what the page draws. Whether an engine can play a spec is what `check` is for, and a page is of the whole piece.
- **Decision:** rows that are the same are drawn once with their number — **Why:** the owner asked that of `show` in M005.
- **Deferred:** whether the real pages of `gathering.json` and one Greek piece are approved waits at `M013/S02` task 3 — **Why:** only the owner can say.

## 2026-12-27 — executing M013/S01

- **Decision:** the arrangement table gives each entry's bars, counted through the piece as `show` counts them, and its start and length in whole notes — **Why:** the first is the number `--bars` takes, and the second is exact where a passage is cut short or has no meter.
- **Decision:** the density table marks a cell whose passage does not play the lane with "not played here" — **Why:** a chance there has no effect, and the figure alone would mislead.
- **Decision:** the README and chapter 8 of the guide got their lines on `page` with task 1, and not with task 2 as planned — **Why:** the drift check asks for both in the change that touches the command.

## 2026-12-27 — executing M013/S02

- **Decision:** a level of the meter is "each bar of the meter", and a scale is "in members of the scale *field* counted from step 0" — **Why:** the design left both open, and the member numbers mean nothing without where they count from.
- **Decision:** the rules of a lane that its passage does not play are shown, with a line that they change nothing — **Why:** every statement is to be readable, and the rules alone would suggest that the lane sounds.
- **Decision:** a note is drawn as long as it sounds, so the next hit of its lane that sounds cuts it short, and a row ends it too — **Why:** the language gives a lane one line. A note held into the next row of eight bars is not carried over, which its start and its rule still tell.
- **Decision:** the playings of one passage share one scale, and each passage has its own — **Why:** it is within a passage that playings are compared.
- **Decision:** a hollow mark stands at the height the hit would have had — **Why:** the voice, step and loudness of a silent hit are decided by the language as if it sounded.
- **Decision:** a bar with very few pulses counts for more than them against the limit of 65,536 — **Why:** its row of drawings takes as much of a page as a full one.
- **Decision:** what a reader new to the project got wrong from the page of `gathering.json` alone is mended in its words. "3 and 4 of every 8" is "counts 3 and 4 of every 8", since it read as so many out of eight. "with 8 made 7" is "with 7 in place of 8". Chance "chooses", and only pictures are "drawn". The key says that counts start at 0, that bars are those of the passage, that a silent hit takes its turn, and that a note ends where the next sounds — **Why:** the plan asks for what misleads to be mended. The first two change words in the table of the design, which the owner approved, so the owner is shown them.
- **Decision:** left as they are, of what the reader found: entries stand under their passage and so not in order, a fraction may be a length or a chance, and which of several causes silenced a hit is not marked — **Why:** the first is the approved layout, the second is how a spec writes both, and the third is in the rules beside the lane.
- **Decision:** in print the lanes of a row of bars stay together, but for the first of a passage, which has the rules beside it — **Why:** with its rules it is often most of a sheet.
- **Q:** (deferred from planning) Are the real pages of `gathering.json` and the First Delphic Hymn approved as they are, with the two changes to the approved wording? — **A:** "yes, approved - close the slice and write the report".

## 2026-12-27 — after the report of M013, before it ships

- **Q:** Are three faults seen on the page of the Achorripsis study mended in this milestone, or does it ship as it is: a wide density table loses columns on paper, the strip cuts the numbers of its entries, and "count 0 of every 1" is not plain? — **A:** "yes", to mending them.
- **Decision:** a table is in pieces only on paper, and only where its entries do not fit; the longest figure in it says how many do — **Why:** on a screen the table scrolls, and one table is easier to read across. The page holds such a table twice, once for each.
- **Decision:** `{"residue": [1, [0]]}` is "every pulse" for what a lane plays, and "every count" elsewhere — **Why:** elsewhere it may be of the steps of a scale.
- **Decision:** an entry too short for some of its passage's name has only its number in the strip — **Why:** the table below has the name, and a lone "…" says nothing.
