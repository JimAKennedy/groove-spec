---
class: gated
---

# M011 — report: A field can change as it plays

Written at the review gate of `/jk:auto`, from the ledger, git and the decisions file, on branch
`milestone/M011-moving-fields` at `10b4551`. The next step is a person reading it and choosing whether
to run `/jk:ship`.

The branch was then rebased onto `main`, which gave every commit named here another name. The pull request lists them as they became, and what
every gate returned on them.

## M011 — A field can change as it plays

A person can make a scale or a density move while a passage plays, and lay out a whole piece as a grid of
densities.

**Demo:** A grid of lanes and sections, each cell with its own density, over a sieve whose moduli change on the way.

Ledger: `docs/plans/voices-and-chance/ledger.md`

### Slices

| Slice | Title | Rows | Status |
|---|---|---|---|
| M011/S01 | Moduli change within a passage | VC32 | done |
| M011/S02 | Density moves, and is laid out as a grid | VC33, VC34, VC35 (accepted), VC36 (accepted), VC37 (accepted), VC38 (accepted) | done |

### Definition of done

**M011/S01**

- [x] The design settles, and the owner approves before code: how new moduli are given, and what becomes of a remainder the new modulus has no room for: dropped, wrapped or refused, as the document says
- [x] A change of moduli keeps the formula, and never replaces it with its members
- [x] The language design's open question on changing moduli is answered, with examples from published sources

**M011/S02**

- [x] The chance of a hit can move from one value to another over a span of bars
- [x] A piece can be written as densities by lane and section, and each cell is a law that can be read back
- [x] The owner has heard a piece made this way

### Validation

Every token, run on `10b4551` with a clean tree. `wasm` and `guide` are not tokens of these slices, and were run too.

| Token | Result |
|---|---|
| `format` | exit 0 |
| `doc-discipline` | exit 0 |
| `unit` | exit 0: 100% tests passed out of 347 |
| `asan` | exit 0: 100% tests passed out of 347 |
| `gcc` | exit 0: 100% tests passed out of 347 |
| `wasm` | exit 0: 100% tests passed out of 348 |
| `fixtures` | exit 0: tests/fixtures/euclid.json is up to date tests/fixtures/sieves.json is up to date |
| `schema` | exit 0: check_schema: 50 examples, 33 documents and 2266 cases checked |
| `conformance` | exit 0: run_conformance: 2266 cases passed, and 57 specs of the guide compare_command: 2345 cases agree |
| `examples` | exit 0: 100% tests passed out of 1 |
| `random` | exit 0: compare_random: 12000 specs, 0 differ; 4759 performs, 2350 malformed, 1824 missing-capability, 1202 unknown-name, 814 invalid-argument, 422 unsupported, 401 passage-length, 187 circular-name, 41 period-too-long |
| `guide` | exit 0: ℹ pass 45 ℹ fail 0 |

CI has not run on these commits, and the branch has not been pushed. The push that opens the pull request runs it, on Linux, macOS
and Windows.

### To look at twice

- **`main` has moved since the branch was cut**, by one commit of ten Ancient Greek and Byzantine pieces. `/jk:ship` rebases onto it. The two merge
  without a conflict, and `check` of this branch calls all ten pieces valid. The full set of gates has not run on the two together.
- **A remainder the new modulus has no room for wraps unless told.** The recommendation was to refuse it and name both ways, and the owner chose this.
  So a spec that did not think of it plays, and `"drop"` is there for the other meaning.
- **The operator `moduli` is not a transcription of Xenakis.** The published analyses that could be read have remainders changed by hand as well as
  moduli. Exarchos's thesis could not be opened.
- **A hit that a shift has moved has the chance of the pulse it came from**, and a `loop` repeats the draws while the chance goes on moving. Both
  are calls made while building, and are in the design now.
- **An `at` or a `span` past the end of an entry is allowed, with no warning.** The reader of the README noticed that such a change never comes. The
  README now says so, and `check` does not.
- **The random specs changed.** Most `keep` laws beside a grid's cells are now dropped as the specs are made, since the two together are refused and few
  grids were being played. Fewer random specs try that refusal; the cases have it.
- **The Python evaluator's own search for untested readings** tried 91 wrong ones, and 18 passed every case. Cases were added that catch 17.
  The last gives no different result.
- **The owner heard the demo as a plain synthesizer rendering** of the MIDI file. It has not been tried here in a DAW.
- **S02 stood at `open` in the ledger until its last task was committed**, and never at `in-progress`. A commit of its own marks it done.
- **Versions 5, 6 and 7 are in no release.** `docs/library.md` tells a reader to fetch `v4.0.0`, which has none of them.
- **The guide has no chapter for any of this**, nor for lengths and dynamics. M012 of its ledger ends with scales.
- **A page that lays out a spec, `groovespec page`, is approved for a milestone of its own** after this one. No ledger holds it yet.

### Traceability

- `fb56736` Plan M011: moduli that change within a passage, density that moves, and a grid — M011/S01
- `34e1068` M011/S01: Moduli change, and a lane can change as it plays — M011/S01; VC32
- `0b9778d` M011/S01: The example engine plays a lane that changes, and the pages show one — M011/S01
- `0bec568` M011/S02: A chance moves, and a grid gives one to each section — M011/S02; VC33,VC34
- `9cc6f8b` M011/S02: The programs and the example engine play a grid, and the pages show one — M011/S02
- `68724eb` M011/S02: A piece written as densities, heard, and what stopped a new reader is mended — M011/S02
- `10b4551` M011/S02: Mark the slice done in the ledger — M011/S02

**Untraced commits:** none.

## Decisions

The contents of `M011-decisions.md`.

### 2026-12-27 — planning M011

- **Decision:** one design covers both slices — **Why:** each makes something that was fixed for a passage depend on the time.
- **Q:** What becomes of a remainder that a smaller modulus has no room for, where the spec does not say? — **A:** It wraps unless told, with `"drop"` as the other choice. The recommendation was to refuse and name both.
- **Q:** Where does a pattern that comes in at a bar count from? — **A:** The start of the passage, as recommended.
- **Q:** Where does a grid of densities live? — **A:** Across the arrangement, as recommended: a row for each lane and a column for each entry.
- **Q:** Is the rest of the design approved: the operator `moduli`, `then`, a chance that moves with every pulse over a span of bars, and the grid? — **A:** Approve.
- **Decision:** the operator is not offered as a transcription of Xenakis — **Why:** *Psappha* and *Nomos Alpha*, read in Besada (2022) and Besada, Barthel-Calvet and Pagán Cánovas (2021), each change remainders by hand as well as moduli. Exarchos's thesis could not be opened, and its site did not answer.
- **Deferred:** whether the piece made from a grid sounds right waits at `M011/S02` task 3 — **Why:** only the owner can say.

### 2026-12-27 — executing M011/S01, task 1

- **Decision:** `then` on a `pitch` statement or a law is allowed without a `from` of its own; its numbers are steps until the first change, and members after it — **Why:** a line may move from the lane's own steps into a scale, and refusing it would need a rule of its own.
- **Decision:** a number that a later scale has no member for is refused at the number, whichever scale lacks it — **Why:** the number is written once, and that is where it is mended.
- **Decision:** `at` is a bare number of bars, judged when the spec is read, as is the meter it needs — **Why:** the approved design writes it so, and both are plain from the text.
- **Decision:** a result gives one item for each different time at which a lane changes, whichever statements change it, and each holds the whole lane — **Why:** an engine then has one thing to switch between, and need not put parts together.
- **Decision:** `maxChanges` may be 0, which is also what an engine says that leaves it out — **Why:** an engine that can change no lane has a way to say so.
- **Decision:** changes that name no modulus, and a new modulus below 1, are refused when the pattern is evaluated, not when it is read — **Why:** that is where every other operator's arguments are judged.
- **Decision:** a `residue` that loses every remainder still has its modulus, which counts in the period and can be changed again — **Why:** the formula is kept, so what is silent in it is still there.
- **Decision:** two cases of version 6 were renamed, from `…-in-version-6` to `…-without-from` — **Why:** a case whose name ends so is run once and not raised to later versions, and these hold in every version.

### 2026-12-27 — executing M011/S02, task 1

- **Decision:** a hit that a shift has moved has the chance of the pulse it came from, as it has that pulse's draw — **Why:** a shift moves what the lane plays, and a chance taken from the new pulse would change which hits there are.
- **Decision:** a `loop` repeats the draws and not the chance, which goes on moving — **Why:** otherwise a span longer than the loop would never be crossed.
- **Decision:** a cell of two that are the same chance still moves, and needs `movingKeep` of an engine — **Why:** what an engine needs is plain from how the spec is written, with no arithmetic.
- **Decision:** a cell for a lane that its section does not play is read and has no effect, and a cell beside a `keep` law of the passage is refused even so — **Why:** one row then covers a whole piece, and two laws for the same hits are always a mistake.
- **Decision:** the result gives a grid's laws with each entry, and the lanes of a passage without them — **Why:** a passage is given once, however many sections play it with different cells.
- **Decision:** an engine that has no arrangements is told only of those, and one with no grid only of the grid — **Why:** what lies inside a thing it cannot play is no use to it.
- **Decision:** `hitAt`, `heard` and `sounds` take the grid's law as a last argument that may be left out — **Why:** no program written for version 6 has to change, and none of them allocates.

### 2026-12-27 — executing M011/S02, task 2

- **Decision:** `show` lists a grid's chances last, one line for each entry it shows, and not as a table — **Why:** a table grows wider with every section, and `--bars` already chooses which sections are shown.
- **Decision:** `drums.cpp` refuses a grid, as it refuses a lane that changes — **Why:** it stays the least that an engine needs.

### 2026-12-27 — executing M011/S02, task 3

- **Decision:** the piece is `examples/pieces/gathering.json`, of 28 bars in four sections — **Why:** it has every form of cell but `null`, a scale and a rhythm that turn on their moduli, and an end that thins out to almost nothing.
- **Decision:** a reader who had seen only the README wrote a valid spec at the first try. What made them look twice is mended in the README, and `show` now begins its last lines with `grid,` — **Why:** a law of the passage's own is not listed there, and they took it for forgotten.
- **Decision:** an `at` or a `span` past the end of an entry stays allowed, with no warning — **Why:** one passage may play for different lengths, and the README now says what happens.
- **Q:** The owner hears the demo, `examples/pieces/gathering.json`: does it sound right, and may the slice be closed? — **A:** "yes"
- **Q:** The owner asked for "a groove-spec utility option that outputs a webpage laying out a groove-spec nicely on the page, with a section for parts, passages, the arrangement and the density table". Is it a command, `groovespec page`, in a milestone of its own after M011? — **A:** "yes"
- **Decision:** nothing of that page is in M011 — **Why:** it would widen the slice. Its milestone is written into a ledger once M011 has merged.
