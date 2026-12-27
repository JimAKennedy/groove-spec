---
class: gated
---

# M008 — report: One drum can have several sounds

Written at the review gate of `/jk:auto`, from the ledger, git and the decisions file, on branch
`milestone/M008-several-sounds` at `2e3baf9`. The next step is a person reading it and choosing whether
to run `/jk:ship`.

## M008 — One drum can have several sounds

A person with a drum machine can say which of a drum's sounds each hit takes, or tune it by a few steps, and
a person who writes only kick, snare and hats sees no change at all.

**Demo:** A hat that opens once a bar and toms that go round two sounds, in a MIDI file that plays on a drum machine. With
the two choosing statements taken out, the same spec gives the same hits.

Ledger: `docs/plans/voices-and-chance/ledger.md`

### Slices

| Slice | Title | Rows | Status |
|---|---|---|---|
| M008/S01 | Drum specs are held to their meaning | VC01, VC02, VC03, VC04, VC05 | done |
| M008/S02 | A lane names its sounds | VC06, VC07, VC08, VC09, VC10, VC11 | done |
| M008/S03 | A drum can be tuned | VC12, VC13 | done |
| M008/S04 | A drum machine plays them | VC14, VC15, VC16 (accepted) | done |

### Definition of done

**M008/S01**

- [x] A version 4 document is read, and every case that performs gives the same result with its version raised to 4
- [x] `groovespec needs` gives the declaration it gave before for every case that existed before the slice
- [x] Random valid and refused specs give the same answer in both evaluators, in CI, from a seed that is printed, and a planted difference is seen to fail
- [x] A period beyond one evaluator's own limit is not counted as a difference
- [x] A document may have a title and comments from version 4, and they change nothing that it plays

**M008/S02**

- [x] The design settles, and the owner approves before code: how `cycle` counts hits, what a silent hit does to it, how voices act with processes, and what an unchosen voice is
- [x] A lane can name voices, and each hit takes one by position or in turn
- [x] A lane that uses neither has no new field in its result
- [x] An engine that holds fewer voices than a chosen lane names is told how many it needs
- [x] Voices are shown by `groovespec show`, and `needs` asks for them
- [x] The two evaluators agree on every new case and on random specs with voices, and the README shows a hat that opens

**M008/S03**

- [x] A lane can declare steps around its own sound, and each hit takes one as it takes a voice, with 0 where nothing chooses
- [x] A step outside the declared range is refused at its place
- [x] An engine declares which steps and what range it can tune, and refuses the rest by name
- [x] A lane may have both voices and steps, and the README shows a tuned drum with no note or key in it

**M008/S04**

- [x] `midi-engine` writes each voice as its own note, given by `--note hat.open=46`, or guessed only where General MIDI has that drum
- [x] A voice it cannot guess, and a tuned lane it was not told where to play, are refused with the option to use
- [x] Ahead and live still give the same hits, with their voices and steps, and live still allocates nothing
- [x] The command and library pages say how to write drums alone first, and then how to add voices, and every output on them is generated
- [x] The owner has heard the demo

### Validation

Every token, run on `2e3baf9` with a clean tree. `wasm` and `guide` are not tokens of these slices, but CI requires them.

| Token | Result |
|---|---|
| `format` | exit 0 |
| `doc-discipline` | exit 0 |
| `unit` | exit 0: 100% tests passed out of 254 |
| `asan` | exit 0: 100% tests passed out of 254 |
| `gcc` | exit 0: 100% tests passed out of 254 |
| `wasm` | exit 0: 100% tests passed out of 255 |
| `fixtures` | exit 0: tests/fixtures/euclid.json is up to date tests/fixtures/sieves.json is up to date |
| `schema` | exit 0: check_schema: 32 examples, 33 documents and 1101 cases checked |
| `conformance` | exit 0: run_conformance: 1101 cases passed, and 57 specs of the guide compare_command: 1166 cases agree |
| `examples` | exit 0: 100% tests passed out of 1 |
| `random` | exit 0: compare_random: 12000 specs, 0 differ; 4523 performs, 2811 malformed, 1650 missing-capability, 1231 circular-name, 900 unknown-name, 418 passage-length, 327 unsupported, 140 invalid-argument |
| `guide` | exit 0: ℹ pass 45 ℹ fail 0 |

CI has not run on these commits, and the branch has not been pushed. The push that opens the pull request runs it, on Linux, macOS
and Windows.

### To look at twice

- **Changed after the owner's pause.** The owner heard the demo, accepted the pages, and chose that the first voice of a lane is guessed
  by its name. That changed `examples/midi-engine/main.cpp`, its test, the approved design and one paragraph of `docs/command.md`.
  The owner has not read that paragraph as it is now. The two demo files are byte for byte what they were.
- **A test that measures time failed once.** `Perform.TimeGrowsInProportionToAChain`, which this milestone did not change, failed in the
  `gcc` gate while ten gates ran at once, and passed 8 times of 8 alone. Nothing was changed for it. A busy CI machine could
  fail it too.
- **A release is needed before the library page is true for others.** `docs/library.md` tells a reader to fetch `v3.0.0`, which has no voices
  or tuning. The tag there is to be raised when the next release is made.
- **`drums.cpp` was not in the plan.** It was added so that the first code on the library page is for drums alone.
- **Holes in the cases were found and filled.** Python evaluators with one planted misreading each were run against the cases. For voices, 33 of 141
  passed every case, and cases were added for them, but those 33 were not run again one by one. For tuning, 70 real holes were found, and all 70
  are now caught.
- **The guide does not teach voices or tuning**, and the guide's and the web binding's JavaScript hits do not say their voice or step.
  `docs/javascript.md` says so.

**Found by the readers of the pages, older than this milestone, and left alone:**

- A lane that nothing plays is refused without its name being given, and the README's statement that every lane needs a `play` is not true of a
  spec with an arrangement.
- A key of a later version, such as `voices`, is refused as not allowed, without naming the version it needs.
- `midi-engine` guesses a lane's note without comment, so two lanes can have the same one. `stratum`, which it also uses, is not
  explained on the page.
- `midi-engine` puts a space between a file's name and the line, and tells of one missing option at a time.

### Traceability

- `577f752` Plan M008: drum specs held to their meaning, voices, tuning and a drum machine — M008/S01
- `a9a8055` Record what an engine needs for every drum spec there is — M008/S01; VC03
- `2511ec8` Read version 4, with a title and comments — M008/S01; VC01, VC02, VC05
- `f19978e` Compare the two evaluators over random specs — M008/S01; VC04
- `171cc3a` Let a lane name its sounds, and each hit take one — M008/S02; VC06, VC07, VC08, VC09, VC10
- `7f4de0c` Show the voices of a lane below its hits — M008/S02; VC11
- `1fc7d3e` Let a lane be tuned by steps round its own sound — M008/S03; VC12, VC13
- `0d5a642` Show the steps of a tuned lane below its hits — M008/S03
- `54ca12a` Play voices and tuned drums in the example engine — M008/S04; VC14
- `dede17a` Put drums alone first on the pages, and voices after — M008/S04; VC15
- `2e3baf9` Guess the first voice of a lane by its name too — M008/S04

**Untraced commits:** none.

## Decisions

The contents of `M008-decisions.md`.

### 2026-12-25 — assessment

- **Q:** Are the four milestones and their order right? — **A:** "I'll go with your recommendations": yes.
- **Q:** Must a random choice in a passage say whether it repeats or redraws, or should leaving it out mean `repeat`? — **A:**
  It must say, as recommended.
- **Q:** Does M008 run beside the guide's M006? — **A:** Yes, as recommended.
- **Decision:** each milestone has a schema version of its own, 4 to 7 — **Why:** a released version cannot gain constructs, since
  its readers would call them malformed.
- **Decision:** the chapters of the later paths are a milestone of the guide's ledger, M012 — **Why:** a milestone lands on one
  branch, and the language would otherwise wait for the guide's page.

### 2026-12-25 — planning M008

- **Decision:** one design covers the four slices — **Why:** S03 and S04 reuse what S02 settles.
- **Decision:** `comment` in place of the vision's "notes" — **Why:** in a language for music, notes are something else.
- **Q:** Is the design approved, with its three choices: a lane that nothing chooses for plays its first voice, a silenced hit
  still takes its turn in a cycle, and text is called `comment`? — **A:** Approved.

### 2026-12-25 — planning M008/S01 to S04

Nothing was asked: the design is approved, and the code raised no question that it leaves open. These are choices made on the owner's behalf.

- **Decision:** a `title` or `comment` may be an empty string — **Why:** it plays nothing either way, so there is nothing to refuse.
- **Decision:** a choosing statement on a lane that its passage does not play is still evaluated, and still asks an engine for what
  it uses — **Why:** a process on such a lane already does, and a wrong name should not hide.
- **Decision:** a lane whose choice makes its period too long is refused at the choosing statement — **Why:** that is the statement to change.
- **Decision:** the hits that the JavaScript module lists do not say their voice yet, though its result does, and
  `docs/javascript.md` says so — **Why:** the page that needs it is M012's, in the guide's ledger.
- **Decision:** the empty branch of the guide's M007 stays as it is — **Why:** it holds no commit of its own.
- **Deferred:** whether the demo sounds right, and whether the pages put drums first, wait at `M008/S04` task 3 — **Why:** only the owner can say.

### 2026-12-25 — building M008/S02

- **Decision:** `else` beside `cycle` is malformed, at the value of `voice` — **Why:** the design says a choice has either `cycle`, or
  `where` and `else`; an `else` that nothing can reach would be a mistake worth telling.
- **Decision:** a voice's `lane` is judged before its other values, wherever it is written — **Why:** which names are voices depends on
  the lane, as what a process holds depends on its `type`.
- **Decision:** `needs` learnt to ask for voices in task 1, and not in task 2 as planned — **Why:** a test holds it to every case, and
  the cases with voices came in task 1.

### 2026-12-25 — building M008/S02 task 2 and M008/S03

- **Decision:** `show` gives a voice the first character of its name that no voice before it took, or else the next free capital, and
  `?` when none is left — **Why:** the design asks for a letter for each voice and does not say which.
- **Decision:** a step is written under its hit with its sign, and a bar whose steps would touch has them as a list — **Why:** the plan
  says to use a list where a step takes more columns than there are.
- **Decision:** both ends of a tuned lane's range are compared with the engine's, and each that is beyond is told on its own, the low one
  first — **Why:** the design names one refusal, `pitch-range`, and a person needs both numbers to mend the spec.
- **Decision:** ranges are compared as numbers of steps, whatever the units — **Why:** an engine that lacks the unit is told so already, and
  a comparison in octaves would then compare what it cannot play.

### 2026-12-25 — building M008/S04 task 1

- **Decision:** a voice whose guessed drum another voice of the lane already has is not guessed, and the program asks for its `--note` —
  **Why:** two voices on one note would sound alike, which hides what the spec says.
- **Decision:** a lane with both voices and steps takes `--tuned LANE.VOICE=N`, each voice on a channel of its own — **Why:** the design
  does not cover a lane with both; one channel has one instrument, so two voices on it would be two notes of one drum.
- **Decision:** a tuned channel starts with General MIDI's Synth Drum — **Why:** without it a player that has no other sound uses a piano.
  A DAW plays the instrument it is given.
- **Decision:** `--note` for a tuned lane, and `--tuned` for one that is not, are refused with the option to use — **Why:** either would
  otherwise be silently ignored.

### 2026-12-25 — building M008/S04 task 2

- **Decision:** a small engine for drums alone, `examples/midi-engine/drums.cpp`, was added, and the first sections of `docs/library.md` show its
  code — **Why:** the page shows only code that is built and tested, and the example engine's code now has voices and steps in it.
- **Decision:** the first voice in a lane's list keeps the lane's note whatever it is called, as the design says, and a voice that would then
  have the same note is refused with both options named — **Why:** guessing the first by its name would change the approved design. A
  reader who listed `high` first found it surprising, so the owner is asked at the pause.

### 2026-12-26 — the pause at M008/S04 task 3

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
