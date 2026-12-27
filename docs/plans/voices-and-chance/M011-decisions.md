---
class: gated
---

# M011 — decisions

Append-only. Every question asked while planning and executing M011, its answer,
and every choice made on the owner's behalf.

## 2026-12-27 — planning M011

- **Decision:** one design covers both slices — **Why:** each makes something that was fixed for a passage depend on the time.
- **Q:** What becomes of a remainder that a smaller modulus has no room for, where the spec does not say? — **A:** It wraps unless told, with `"drop"` as the other choice. The recommendation was to refuse and name both.
- **Q:** Where does a pattern that comes in at a bar count from? — **A:** The start of the passage, as recommended.
- **Q:** Where does a grid of densities live? — **A:** Across the arrangement, as recommended: a row for each lane and a column for each entry.
- **Q:** Is the rest of the design approved: the operator `moduli`, `then`, a chance that moves with every pulse over a span of bars, and the grid? — **A:** Approve.
- **Decision:** the operator is not offered as a transcription of Xenakis — **Why:** *Psappha* and *Nomos Alpha*, read in Besada (2022) and Besada, Barthel-Calvet and Pagán Cánovas (2021), each change remainders by hand as well as moduli. Exarchos's thesis could not be opened, and its site did not answer.
- **Deferred:** whether the piece made from a grid sounds right waits at `M011/S02` task 3 — **Why:** only the owner can say.

## 2026-12-27 — executing M011/S01, task 1

- **Decision:** `then` on a `pitch` statement or a law is allowed without a `from` of its own; its numbers are steps until the first change, and members after it — **Why:** a line may move from the lane's own steps into a scale, and refusing it would need a rule of its own.
- **Decision:** a number that a later scale has no member for is refused at the number, whichever scale lacks it — **Why:** the number is written once, and that is where it is mended.
- **Decision:** `at` is a bare number of bars, judged when the spec is read, as is the meter it needs — **Why:** the approved design writes it so, and both are plain from the text.
- **Decision:** a result gives one item for each different time at which a lane changes, whichever statements change it, and each holds the whole lane — **Why:** an engine then has one thing to switch between, and need not put parts together.
- **Decision:** `maxChanges` may be 0, which is also what an engine says that leaves it out — **Why:** an engine that can change no lane has a way to say so.
- **Decision:** changes that name no modulus, and a new modulus below 1, are refused when the pattern is evaluated, not when it is read — **Why:** that is where every other operator's arguments are judged.
- **Decision:** a `residue` that loses every remainder still has its modulus, which counts in the period and can be changed again — **Why:** the formula is kept, so what is silent in it is still there.
- **Decision:** two cases of version 6 were renamed, from `…-in-version-6` to `…-without-from` — **Why:** a case whose name ends so is run once and not raised to later versions, and these hold in every version.

## 2026-12-27 — executing M011/S02, task 1

- **Decision:** a hit that a shift has moved has the chance of the pulse it came from, as it has that pulse's draw — **Why:** a shift moves what the lane plays, and a chance taken from the new pulse would change which hits there are.
- **Decision:** a `loop` repeats the draws and not the chance, which goes on moving — **Why:** otherwise a span longer than the loop would never be crossed.
- **Decision:** a cell of two that are the same chance still moves, and needs `movingKeep` of an engine — **Why:** what an engine needs is plain from how the spec is written, with no arithmetic.
- **Decision:** a cell for a lane that its section does not play is read and has no effect, and a cell beside a `keep` law of the passage is refused even so — **Why:** one row then covers a whole piece, and two laws for the same hits are always a mistake.
- **Decision:** the result gives a grid's laws with each entry, and the lanes of a passage without them — **Why:** a passage is given once, however many sections play it with different cells.
- **Decision:** an engine that has no arrangements is told only of those, and one with no grid only of the grid — **Why:** what lies inside a thing it cannot play is no use to it.
- **Decision:** `hitAt`, `heard` and `sounds` take the grid's law as a last argument that may be left out — **Why:** no program written for version 6 has to change, and none of them allocates.

## 2026-12-27 — executing M011/S02, task 2

- **Decision:** `show` lists a grid's chances last, one line for each entry it shows, and not as a table — **Why:** a table grows wider with every section, and `--bars` already chooses which sections are shown.
- **Decision:** `drums.cpp` refuses a grid, as it refuses a lane that changes — **Why:** it stays the least that an engine needs.

## 2026-12-27 — executing M011/S02, task 3

- **Decision:** the piece is `examples/pieces/gathering.json`, of 28 bars in four sections — **Why:** it has every form of cell but `null`, a scale and a rhythm that turn on their moduli, and an end that thins out to almost nothing.
- **Decision:** a reader who had seen only the README wrote a valid spec at the first try. What made them look twice is mended in the README, and `show` now begins its last lines with `grid,` — **Why:** a law of the passage's own is not listed there, and they took it for forgotten.
- **Decision:** an `at` or a `span` past the end of an entry stays allowed, with no warning — **Why:** one passage may play for different lengths, and the README now says what happens.
- **Q:** The owner hears the demo, `examples/pieces/gathering.json`: does it sound right, and may the slice be closed? — **A:** "yes"
- **Q:** The owner asked for "a groove-spec utility option that outputs a webpage laying out a groove-spec nicely on the page, with a section for parts, passages, the arrangement and the density table". Is it a command, `groovespec page`, in a milestone of its own after M011? — **A:** "yes"
- **Decision:** nothing of that page is in M011 — **Why:** it would widen the slice. Its milestone is written into a ledger once M011 has merged.
