---
class: gated
---

# M016 — report: A section is plain to read, and to find

Written at the review gate of `/jk:auto`, from the ledger, git and the decisions file, on branch
`milestone/M016-sections` at `ef2f672`. The next step is a person reading it and choosing whether
to run `/jk:ship`.

## M016 — A section is plain to read, and to find

A person can lay out a piece in sections of any length without borrowing an instrument to measure them, and
find the start of each section in a DAW.

**Demo:** *Achorripsis* says that it has 28 sections of 13/2 whole notes in one line that names no instrument. Its MIDI file
opens in a DAW with a marker and a bar line at each section, and has the notes it had before.

Ledger: `docs/plans/voices-and-chance/ledger.md`

### Slices

| Slice | Title | Rows | Status |
|---|---|---|---|
| M016/S01 | The bars of a MIDI file follow the arrangement | VC41, VC42, VC43, VC44 (accepted) | done |
| M016/S02 | A section has a length of its own | VC45, VC46, VC47, VC48, VC49 (accepted), VC50 (accepted) | done |

### Definition of done

**M016/S01**

- [x] Where an entry ends within a bar, the file has a time signature for the short bar, and the meter's own again where the next entry starts
- [x] In *Achorripsis* each of the 28 sections is six bars of 4/4 and one of 2/4, and starts on a bar
- [x] The file has a marker at the start of every entry, which names its passage and says which playing of it this is
- [x] Where MIDI has no time signature for a short bar, the bar is the shortest that MIDI can write and that holds it, a rest fills the difference, and the engine says so and names the entry
- [x] `17-akea-scale-and-rest.json`, whose second section left 2/3 of a whole note, ends that section with a rest of its own and a bar of 3/4. It has the 203 notes it had before
- [x] A piece whose entries are all whole bars has the time signatures it had before
- [x] No note of any case or example changes its length, pitch or velocity, and none changes its time but those after such a rest, which are later by exactly its length
- [x] The owner has opened the study's file in Cubase and found its sections by bar and by marker

**M016/S02**

- [x] The design settles, and the owner approves before code: how a length is written and which are refused, what `maxEntries` counts, what becomes of a `times` too large to lay out, and where a problem in a repeated entry is reported
- [x] A version 8 entry gives its length as exactly one of `bars`, `pulses` with `of`, or `length` in whole notes
- [x] An entry with `times` performs exactly as that many entries written out: the same starts, playings, draws and cells of a grid
- [x] A grid has a cell for each section, so a row beside `"times": 28` has 28
- [x] Every document of an earlier version performs as before, and with its version raised to 8
- [x] *Achorripsis* names no lane in its arrangement, and has the 3,788 notes it had before
- [x] The README and the guide give `length` for a section, and keep `of` for a length that is a lane's own, such as one walk up a scale

### Validation

Every token, run on the tree of the last commit of S02, before its evidence was added to it.

| Token | Result |
|---|---|
| `unit` | exit 0: 100% tests passed out of 369 |
| `asan` | exit 0: 100% tests passed out of 369 |
| `gcc` | exit 0: 100% tests passed out of 369 |
| `wasm` | exit 0: 100% tests passed out of 370 |
| `fixtures` | exit 0: tests/fixtures/euclid.json is up to date tests/fixtures/sieves.json is up to date |
| `schema` | exit 0: check_schema: 51 examples, 33 documents and 2354 cases checked |
| `format` | exit 0 |
| `conformance` | exit 0: run_conformance: 2354 cases passed, and 148 specs of the guide compare_command: 2559 cases agree |
| `examples` | exit 0: 100% tests passed out of 3 |
| `guide` | exit 0: ℹ pass 100 ℹ fail 0 |
| `random` | exit 0: compare_random: 12000 specs, 0 differ; 4659 performs, 2464 malformed, 1805 missing-capability, 1214 unknown-name, 965 invalid-argument, 361 passage-length, 335 unsupported, 167 circular-name, 30 period-too-long |
| `doc-discipline` | exit 0 |
| `references` | exit 0 |

CI has not run on these commits, and the branch has not been pushed.

### What a reader will notice

- An entry of an arrangement can give its `length` in whole notes, such as `"13/2"`, and say how many `times` it plays. This is version 8 of the language. Earlier versions play as they did, and an engine's declaration has nothing new in it.
- *Achorripsis* has one entry, `{"passage": "field", "length": "13/2", "times": 28}`, and no lane measures its sections. Eleven other studies give a `length` too, which the owner asked for on reading the first report.
- A MIDI file has a marker at the start of each section, and a short bar where a section ends within one, so every section starts on a bar line. All 36 files in the repository were made again.
- *Akea* has a rest of one more pulse of 1/12 at the end of its second section, written in its spec. Its notes from there on are later by that much. Without that rest it is also a test, with a last bar of every size in triplet eighths.
- The README and chapter 4 teach `length`, chapter 20 teaches `times`, and chapter 8 says what a DAW may leave out when it imports a MIDI file.

### To look at twice

- **Cubase can drop the bars of a file.** With *Ignore Master Track Events on Merge* on, it keeps the project's own time signature, and sections then start in the middle of bars. Chapter 8 says so.
- **The check in Cubase was made in S01.** S02 changed the spec of *Achorripsis* after it, and its MIDI file is the same, byte for byte.
- **A drum chapter may now use any version.** The test names what it may not show instead: voices, chance, pitch, `then` and `moduli`.
- **The programs still say "entry".** An entry with `times` is counted as that many, so the third section is "entry 3".
- **One run of the random specs was red.** The fault was in the new comparison and not in either evaluator. It is mended, and the seed that failed passes.
- **Poly was not looked at.** An engine with an earlier library refuses a version 8 spec as unsupported until it takes in the new one.
- **The last commit of a slice was tested as a temporary commit** with the same content, since the check for drift looks only at commits.

### Traceability

- `1225cb4` Plan M016/S01: the bars of a MIDI file follow the arrangement — M016/S01
- `d2d8f2b` M016/S01: An entry ends with a bar of its own length — M016/S01; VC41
- `f4edfd5` M016/S01: A marker says where each section starts — M016/S01; VC42
- `6423710` M016/S01: Every MIDI file is made again — M016/S01; VC43
- `01464d6` M016/S01: The slice is closed, and the guide says what a DAW may leave out — M016/S01; VC41, VC42, VC43
- `55608d7` Plan M016/S02: a section has a length of its own — M016/S02
- `8c6d68e` M016/S02: An entry has a length of its own, and is played so many times — M016/S02; VC45, VC46
- `40e81f2` M016/S02: Achorripsis is one entry, played 28 times — M016/S02; VC46, VC47
- `b37dad2` M016/S02: The guide and the README give a section its own length, and the slice is closed — M016/S02; VC45, VC46, VC47, VC48
- `b062794` M016: The report for the review gate — M016/S02
- `6230709` M016/S02: No Xenakis study measures a section by an instrument — M016/S02; VC47
- `581fb78` M016: The report again, after the studies — M016/S02
- `ef2f672` M016/S02: Akea without its rest tests every leftover of a bar — M016/S02; VC41

**Untraced commits:** none.

## Decisions

The contents of `M016-decisions.md`.

### 2026-12-30 — planning M016

- **Q:** Is the design of version 8 approved: `length`, and `times` as entries written out, with `maxEntries` counting sections, no greatest `times` in the language, and a problem reported at the entry as written? — **A:** Approve, as recommended ("those answers are good").
- **Q:** Where does the guide teach `length`, when a test keeps drum chapters to version 3? — **A:** In chapter 4, as recommended. The test then refuses voices, chance and pitch there, and not a version. Chapter 20 teaches `times`.
- **Q:** The engine also made the 20 ancient Greek and Byzantine MIDI files. Are they made again too? — **A:** All 36, as recommended.
- **Q:** (asked by the owner) "I think for these, the midi engine should shrink the last bar to match the passage end perfectly, and if this isn't possible should pad with the smallest rest so that a valid bar that is slightly larger than required by the passage can be used. Can you check this makes sense and also add to the design" — **A:** It does, and it is in the design. One entry of all there are would need it, the second of *Akea*.
- **Decision:** notes after a rest are later by its length, and the definition of done of S01 now says so — **Why:** it said that no note changes its time, which a rest cannot keep.
- **Q:** Is 43/64 with a rest of 15 ms right for *Akea*, or 11/16? — **A:** Neither. The rest is written in the spec, as one more pulse of 1/12, with the pattern `{"complement": {"residue": [45, [44]]}}` in step with the length. "I think the fact the whole remainder of the arrangement moves out by the amount required by the rest is fine."
- **Decision:** the engine still makes a bar and a rest for any other spec that needs them — **Why:** the owner asked for that first, and nothing in the answer about *Akea* takes it back.
- **Decision:** bars go down to 1/64 — **Why:** a DAW may offer nothing finer.
- **Deferred:** whether the sections of *Achorripsis* are found by bar and by marker in Cubase waits at `M016/S01` task 3 — **Why:** only the owner can say.

### 2026-12-30 — building M016/S01

- **Decision:** the options of each MIDI file are a table in `check_files.py`, and not read from the READMEs as the plan had it — **Why:** a README says some of them in a sentence, such as "36 upwards, four apart from lane to lane". The table made every file as it was, but for bars, markers and the rest in *Akea*.
- **Decision:** the README's options for 12 now give a note for each voice — **Why:** with one for each lane the engine asks for more, so the file could not be made again as written.
- **Decision:** a spec that loops is written as before, though it may be cut within a bar — **Why:** it has no entry that ends, and nothing follows it.
- **Q:** (asked at the pause of `M016/S01`) Are the sections of *Achorripsis* found by bar and by marker in Cubase? — **A:** Yes, once *Ignore Master Track Events on Merge* was off. Its first import kept the project's 4/4, so sections fell in the middle of bars. In the second, sections 2, 3 and 4 start at bars 8, 15 and 22, each at its marker.
- **Q:** (asked by the owner) "We may need to note this somewhere in the guide so that users are aware that DAW specifics relating to MIDI file import / merge need taking into account." — **A:** It is in chapter 8, where the guide first says to take a file to a DAW, and `docs/command.md` links to it.

### 2026-12-30 — building M016/S02

- **Decision:** the page that draws a grid is mended in task 1 and not in task 2 — **Why:** its tests run over every case, so task 1 could not end green without it.
- **Decision:** the programs go on saying "entry 3" for the third section, and count an entry with `times` as that many — **Why:** a spec that writes its entries out is then told the same, byte for byte, and `docs/command.md` says so.
- **Decision:** a row beside a `times` that is too great for the library is `malformed`, and not `too-much-work` — **Why:** it is judged while reading, before anything is evaluated, and no row is so long.
- **Decision:** a drum chapter may show no `then` and no `moduli` either — **Why:** the version kept them out before, and they belong to the path on chance and sieves.
- **Decision:** the refused example of chapter 4 gives its length as `"15/16"`, and no longer as 15 pulses of the kick — **Why:** the message counts in whole notes, so a reader can now find in it what they wrote.

### 2026-12-30 — at the review gate

- **Q:** (asked by the owner) "Can you recreate all the Xenakis studies groovespec json files ... I want to see the new times syntax so that the json files are cleaner" — **A:** The eleven that measured a section in a lane's pulses now give its `length`, and are version 8. Their performances and MIDI files are the same. `times` is in 02 alone, since no other study plays one passage twice running.
- **Decision:** a walk's length is left unreduced, as in `"37/16"` — **Why:** the number on top is then the count of its notes, which the pulses gave before.
- **Decision:** 05, 06, 11 and 12 are as they were, in version 7 — **Why:** 06 counts in whole bars and the others have no arrangement, so version 8 would change nothing in them but which engines can read them.
- **Q:** (asked by the owner) "What about akea? ... Would be good to use it as a test that we can deal with odd leftover segment challenges" — **A:** The study keeps its written rest. A new test takes that rest out, which leaves the 2/3 of a whole note that the study had, and tries every other number of triplet eighths that ends in the fourth bar too. The bars and rests it expects are worked out by hand.
