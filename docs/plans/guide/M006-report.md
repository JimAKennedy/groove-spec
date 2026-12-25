---
class: gated
---

# M006 — report: Anyone can learn the language

Written at the review gate of `/jk:auto`, from the ledger, git and the decisions file, on branch
`milestone/M006-learn-the-language` at `d28a79f`. The next step is a person reading it and choosing whether
to run `/jk:ship`.

## M006 — Anyone can learn the language

A person who has never seen a groove spec can open a web page and learn to write one,
seeing and hearing each change as they make it, and nothing on the page can quietly stop
being true.

**Demo:** On the published page, a reader works through chapters 1 to 8, passes the exercises, and then
writes a spec of their own on the empty page and saves it.

Ledger: `docs/plans/guide/ledger.md`

### Slices

| Slice | Title | Rows | Status |
|---|---|---|---|
| M006/S01 | An excuse names the document it excuses | GG17 (accepted), GG18 | done |
| M006/S02 | The library can be called from JavaScript | GG19 | done |
| M006/S03 | A page where a spec is live | GG20, GG21, GG22, GG23, GG24, GG25, GG26, GG27, GG44, GG45 | done |
| M006/S04 | Chapters 2 to 4: patterns, accents, passages | GG28, GG29 | done |
| M006/S05 | Chapters 5 to 8: change over time, and checking | GG30, GG31 | done |
| M006/S06 | The guide is published | GG32, GG33 | done |

### Definition of done

**M006/S01**

- [x] This repository uses the jk-standards release that has the rule, in CI, pre-commit and `skills-lock.json` alike, and turns it on
- [x] A change that affects two documents and excuses one by name fails for the other, seen by making it
- [x] The commits already on `main` are not affected

**M006/S02**

- [x] A small module performs a text, with or without a declaration, and gives the result or the refusals with their places and sentences
- [x] It answers which hits sound between two times, at which accent level, in an arrangement and in a spec that loops
- [x] It gives what the Python evaluator gives for every conformance case
- [x] It has no dependency at run time, and works in a page and under Node

**M006/S03**

- [x] Chapter 1 works from end to end: its text reads well on GitHub, and on the page its specs can be changed, checked as they are typed, seen on a grid and heard
- [x] A refusal is marked at its place in the text, with the library's sentence
- [x] The grid follows the playback from any bar; tempo can be changed and a lane muted
- [x] An exercise accepts any answer that sounds the same as the model answer, refuses its own starting text, and can show a hint and the answer
- [x] The empty page opens and saves a file, keeps what was typed in the browser and sends it nowhere
- [x] It works with the keyboard alone and on a phone-sized screen, and tells nothing by colour alone
- [x] A test in a real browser covers each of these, and fails when the page logs an error
- [x] Every spec, exercise and model answer in a chapter is run by both evaluators
- [x] Every chapter is on a path and says which at its start, and the drum path says that a reader who writes drums needs nothing else
- [x] A spec, exercise or answer on the drum path that uses anything from after version 3 fails the build, seen by making it
- [x] With a drum spec the page shows no control for a seed, a voice or a pitch, and a browser test holds it to that

**M006/S04**

- [x] A reader can combine, rotate, name and invert patterns; accent from a pattern and from the meter; and put passages in order in different meters
- [x] Each of its chapters ends with an exercise, and its model answer passes
- [x] Each chapter is in the drift map against the sources it is about
- [x] Each sentence about behaviour that a reader relies on cites a test, and the page does not show the citation

**M006/S05**

- [x] A reader can write breaks, builds, reductions and shifts, and predict what they do together
- [x] Chapter 8 takes a reader through every command, reading refusals, completion from the schema in an editor, and checking a spec against an engine; each command shown was run to make its output
- [x] Each of its chapters ends with an exercise, and its model answer passes
- [x] Each chapter is in the drift map against the sources it is about
- [x] Each sentence about behaviour that a reader relies on cites a test, and the page does not show the citation

**M006/S06**

- [x] The guide is public on GitHub Pages, and published again from `main` whenever its tests pass there, and not when they fail
- [x] The page says which release it describes, or which release and later changes
- [x] The README links to it
- [x] The published page has been opened, and chapter 1 worked through on it

### Validation

Every token, run on `d28a79f` with a clean tree. `asan`, `gcc`, `schema`, `fixtures` and
`examples` are not tokens of these slices; CI requires them, but for `gcc`.

| Token | Result |
|---|---|
| `format` | exit 0 |
| `doc-discipline` | exit 0 |
| `unit` | exit 0: 100% tests passed out of 235 |
| `asan` | exit 0: 100% tests passed out of 235 |
| `gcc` | exit 0: 100% tests passed out of 235 |
| `wasm` | exit 0: 100% tests passed out of 236 |
| `fixtures` | exit 0: tests/fixtures/euclid.json is up to date tests/fixtures/sieves.json is up to date |
| `schema` | exit 0: check_schema: 28 examples, 33 documents and 732 cases checked |
| `conformance` | exit 0: run_conformance: 732 cases passed, and 57 specs of the guide compare_command: 794 cases agree |
| `examples` | exit 0: 100% tests passed out of 1 |
| `guide` | exit 0: ℹ pass 45 ℹ fail 0 |

CI has not run on these commits. It passed in every job on Linux, macOS and Windows for the branch as it was before it was
rebased, without the last slice's paths. The push that opens the pull request runs it again.

### To look at twice

- `main` moved while this was at its gate: the plan of `docs/plans/voices-and-chance/` gave M006/S03 two more rows, GG44
  and GG45. The branch was rebased onto it, S03 opened again, and both built. Nothing else changed in the rebase: both sides'
  lines were kept.
- This report replaces one written before that. The commit of that one is still in the list below.
- The guide is public at https://jimakennedy.github.io/groove-spec/, published once from this branch before the rebase, so
  without the paths, and its foot names a commit that the rebase replaced. The merge publishes it again from `main`, for the first time.
- The first two runs that were to publish failed in the `guide` job, and published nothing. The first found a real
  fault, a late first hit on a slow machine. The second was a test that depended on the machine. Both are put right.
- Two checks recorded in `evidence/M006-S05.md` proved nothing when they were written. They were made again, and the file says so.
- Chrome runs every test. Safari was tried by the owner on chapter 1. Firefox has not been tried, nor the settings
  of chapter 8 in VS Code itself.

### Traceability

- `8634f9b` Design and plan the library's JavaScript interface — M006/S02
- `e6a16ac` Require an excuse to name the document it excuses — M006/S01; GG18
- `3b55938` Design the guide's page — M006/S03
- `1c87464` Perform a spec from JavaScript — M006/S02
- `c2fbe8a` Say which hits sound between two times — M006/S02
- `61e658e` Run the library in a page, and document it — M006/S02; GG19
- `24efede` Plan the guide's page — M006/S03
- `ac9dcd4` Write the guide's first chapter — M006/S03; GG26
- `a755cf3` Make a site of the guide's chapters — M006/S03
- `35ae952` Check, mark and draw a spec as it is typed — M006/S03; GG20, GG21
- `5752502` Play a spec in the page — M006/S03; GG22
- `2264ed1` Check exercises by ear, and add the empty page — M006/S03; GG23, GG24
- `7ca8452` Test that anyone can use the page, and add its job to CI — M006/S03; GG25
- `a46cc22` Reset the whole of a box, and not only its text — M006/S03
- `a72201f` Close the guide's page: its tests pass in CI — M006/S03; GG27
- `bcebcfe` Plan chapters 2 to 4 of the guide — M006/S04
- `b4b0be7` Write chapter 2: patterns from parts — M006/S04
- `ff7c92b` Write chapter 3: accents and meter — M006/S04
- `b8a7655` Write chapter 4: passages — M006/S04; GG28, GG29
- `6c0436e` Plan chapters 5 to 8 of the guide — M006/S05
- `7cb75aa` Write chapters 5 to 7: breaks, building and shifting — M006/S05; GG30
- `4f90eb1` Write chapter 8: checking a spec with every tool — M006/S05; GG31
- `153b029` Say what the guide describes, and add the job that publishes it — M006/S06; GG33
- `cbee7fc` Correct the evidence for the editor's settings — M006/S05
- `1e2cb34` Let this branch publish the guide once — M006/S06
- `bd7ccfa` Make a piece's sounds before its first one is due — M006/S06
- `c7f95f1` Test late sounds in a way that does not depend on the machine — M006/S06
- `11a3b5c` Publish the guide from main alone — M006/S06
- `3c01ac3` Close the guide's publishing: it is public, and works in Safari — M006/S06; GG32
- `edd23f6` Report on the milestone — M006/S06
- `d28a79f` Put every chapter on a path, and keep the drum path to drums — M006/S03; GG44, GG45

**Untraced commits:** none.

## Decisions

The contents of `M006-decisions.md`.

### 2026-12-24 — planning M006/S02

- **Q:** Is the design for the JavaScript interface approved, and is an explicit `close()` all right? — **A:** Start the plan. The
  recommendation, an explicit `close()`, stood without a change.
- **Decision:** S02 before S01 — **Why:** S01 waits for a jk-standards release that has issue 154 there, and S02 does not depend on it.
- **Decision:** two names beyond the draft that was approved, `piece.performance` and `piece.lanes` — **Why:** the draft gave the result only as text,
  and a JavaScript object does not keep the order of lanes that are named with numbers.
- **Decision:** the comparison with Python runs in Chrome too, over every case, and fails where there is no Chrome — **Why:** the definition of
  done says it works in a page, and a test that can be skipped does not show that.

### 2026-12-24 — planning and executing M006/S01

- **Q:** (the owner) Plan and build M006/S01 now. — **A:** Done ahead of S02, whose order was decided before jk-standards v0.20.0
  was published that evening.
- **Decision:** the secrets scan, a workflow of jk-standards, moves to v0.20.0 as well — **Why:** one version of it in this repository
  is easier to follow than two.
- **Decision:** plans that have run keep the old form of the excuse in their text — **Why:** they record what was done.
- **Left out:** 0.20.0 can check a single file such as the README for claims and counts. It is not part of this slice.

### 2026-12-24 — planning M006/S03 to M006/S06

- **Q:** S06 must be done before M006 merges, and the guide is published only from `main`, after it. How is the published page proved? — **A:** Publish
  once from the milestone branch, with the owner's go-ahead at that point; after that only `main` publishes.
- **Q:** Which editor? — **A:** CodeMirror 6.
- **Q:** How is a chapter laid out? — **A:** One column of text with live examples in it.
- **Deferred to M006/S06:** the owner's go-ahead to turn on GitHub Pages and publish the branch once.
- **Decision:** S04 to S06 are bounded and get no design — **Why:** `vision.md` lists what each chapter teaches, and S03's design has the form they take.
- **Decision:** each of S03 to S06 is planned at its boundary — **Why:** their plans name code that the slices before them write.
- **Q:** Is the design for the page approved, with a pause after chapter 1 and one before anything is public? — **A:** Yes, approved; go ahead
  with S02 and S03.
- **Deferred to the end of M006/S03:** the owner opens the page and approves how it looks, how it sounds and how chapter 1 is written.

### 2026-12-24 — executing M006/S02

- **Correction:** `piece.lanes` was justified above by lanes named with numbers. No lane can be: a name starts with a letter (design §4.2).
  The name stays, since the performance of an arrangement has its lanes passage by passage and nothing else gives their order in the spec.
  The design and the plan were corrected.

### 2026-12-24 — executing M006/S03

- **Decision:** Tab always leaves the editor, where the design had it do so after Escape — **Why:** nobody has to learn how to get out, and a spec does not need
  Tab to indent.
- **Decision:** stopping, or reaching the end, takes the grid back to the bar it was played from — **Why:** pressing play again then repeats what was just heard.
- **Decision:** the drums are those of the approved recordings, with the hat raised — **Why:** the owner asked for a louder hat. The owner hears it at the pause.
- **Decision:** a piece with too many hits at once to start is stopped, and the page says so — **Why:** a spec may ask for a million in a bar, and the browser would stop answering.
- **Decision:** two loops that agree for 20,000 whole notes are not compared further, and the page says so. An exercise that long is refused when the guide is tested — **Why:** patterns of
  coprime lengths may take years to come round.
- **Decision:** the empty page opens with one kick on it, not with nothing — **Why:** nothing at all is refused, and a first visit would begin with an error.
- **Q:** (the pause after S03) Is the owner happy with how the page looks, how it sounds and how chapter 1 is written? — **A:** Yes: "all looks good except for the Reset button
  doesn't do anything (e.g. doesn't reset the tempo etc.)". Reset now puts back the tempo, the mutes and the bar as well as the text, and stops playing.

### 2026-12-24 — executing M006/S04 and S05

- **Decision:** `vscode-json-languageservice` 5.7.2 joins the packages for testing, and not the prerelease that npm calls the latest — **Why:** the chapter makes a claim about completion, and
  this is what VS Code runs. It is MIT and never reaches the page.
- **Decision:** the last exercise is a spec that is valid and not what was meant — **Why:** no tool finds that, and it is what the chapter ends on.

### 2026-12-24 — executing M006/S06

- **Q:** (deferred from planning) May GitHub Pages be turned on, and the guide be published publicly once from the milestone branch? — **A:** Yes.

### 2026-12-25 — executing M006/S06

- **Q:** Does the published chapter 1 work in Safari? — **A:** "Safari is fine"
- **Decision:** a drum's sound is made before the audio clock is read, and the test for it gives each drum a fixed 100 ms — **Why:** CI's machine was slow enough to make the first hit late, and a test that slows the browser depends on the machine.

### 2026-12-25 — executing M006/S03 again

- **Q:** `main` has given M006/S03 two more rows, GG44 and GG45. Rebase and build them in M006, or move them to a later milestone? — **A:** "yes, rebase and build GG44 and GG45 in M006"
- **Decision:** a chapter says its path in its text, "Everything here is for drums. You need nothing else to write them." — **Why:** a reader on GitHub sees it too. The last three words are added to the vision's, since
  chapter 8 goes on to ask for a compiler.
- **Decision:** the browser test lists every control allowed, and does not look for the words seed, voice and pitch — **Why:** a control by another name would pass.
