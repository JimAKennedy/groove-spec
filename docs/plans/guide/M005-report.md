---
class: gated
---

# M005 — report: Anyone can check a spec, and hear it

Written at the review gate of `/jk:auto`, from the ledger, git and the decisions file, on branch
`milestone/M005-check-and-hear` at `461e6ec`. The next step is a person reading it and choosing whether
to run `/jk:ship`.

## M005 — Anyone can check a spec, and hear it

A person with a spec in a file can find out whether it is right, what it plays, what an
engine needs to play it, and how it sounds, without writing any code.

**Demo:** A spec with a mistake is refused with a sentence and a place; corrected, it is shown bar by
bar, and becomes a MIDI file that plays in a DAW.

Ledger: `docs/plans/guide/ledger.md`

### Slices

| Slice | Title | Rows | Status |
|---|---|---|---|
| M005/S01 | A command explains a spec | GG01, GG02, GG03, GG04 | done |
| M005/S02 | A command shows what plays, and what it needs | GG05, GG06, GG07 | done |
| M005/S03 | An example engine writes a MIDI file | GG08, GG09, GG10 | done |
| M005/S04 | The documents of the new tools cannot drift | GG11, GG12, GG13, GG14, GG15 | done |
| M005/S05 | Three pieces are drafted and heard | GG16 | done |

### Definition of done

**M005/S01**

- [x] `groovespec check` says that a spec is valid, or gives each refusal's file, line, column and sentence
- [x] A refusal against an engine's declaration has a place too: the statement that needs the capability, or for one the whole document needs, what it counts
- [x] `groovespec json` gives what the Python evaluator gives for every conformance case, leaving out the places and sentences only the library has
- [x] It reads a file or standard input, and exits 0 for a valid spec, 1 for a refused one and 2 for wrong use
- [x] A project that includes the library does not build the command, and the library gains no dependency

**M005/S02**

- [x] `groovespec show` gives a grid of what sounds for any range of bars, with accents, and it agrees with `heard` at every pulse of every conformance case that performs
- [x] Bars are those of the meter in force, an entry's bars are counted from its own start and named with it, and a bar cut short is a bar
- [x] Without a meter, lengths are given in whole notes and called that; nothing supposes 4/4
- [x] `groovespec needs` writes a declaration. An engine that declares it passes the check, and one with any item removed, or any number above 1 lowered, does not, over every case that performs

**M005/S03**

- [x] `midi-engine piece.json piece.mid` writes a file whose notes fall at the times the library gives, to the nearest tick, over every conformance case it declares it can play
- [x] Tempo, the number of bars of a spec that loops, and each lane's note are options with stated defaults; an accent level becomes a velocity
- [x] It states what it can play as a declaration, and refuses the rest with the library's sentences
- [x] Played ahead with `hitsOf` and played live with `heard`, a spec gives the same hits, and the live path allocates nothing
- [x] It is a project of its own that uses only the library's public headers, and CI builds it on Linux, macOS and Windows

**M005/S04**

- [x] The README teaches the command in place of the `python3 -c` line, and says of Poly only what Poly then does
- [x] The command's reference and every code excerpt are made from the code and the running command, and the build fails when the committed text differs
- [x] A sentence about behaviour can cite a test, and one that cites a test which does not exist fails
- [x] A count written in prose fails
- [x] A public function or an option that no page mentions fails
- [x] Each of those failures has been seen, by making the mistake on purpose, and is in the evidence
- [x] The local `doc-discipline` token and its CI job build the command they need

**M005/S05**

- [x] There is a spec of about 64 bars for each piece: phasing, a club track, and polymetric
- [x] Both evaluators perform each and give the same hits, and the example engine writes its MIDI file
- [x] Between them they use every pattern operator, accent levels, meters, passages, and all four kinds of process
- [x] The owner of the repository has listened to each and approved it, and the approval is in the decisions file

### Validation

Every token, run on `461e6ec` with a clean tree. `wasm` is not a token of these slices; CI requires it.

| Token | Result |
|---|---|
| `format` | exit 0 |
| `doc-discipline` | exit 0 |
| `unit` | exit 0: 100% tests passed out of 235 |
| `asan` | exit 0: 100% tests passed out of 235 |
| `gcc` | exit 0: 100% tests passed out of 235 |
| `wasm` | exit 0: 100% tests passed out of 232 |
| `fixtures` | exit 0: tests/fixtures/euclid.json is up to date tests/fixtures/sieves.json is up to date |
| `schema` | exit 0: check_schema: 28 examples, 33 documents and 732 cases checked |
| `conformance` | exit 0: run_conformance: 732 cases passed compare_command: 737 cases agree |
| `examples` | exit 0: 100% tests passed out of 1 |

The branch has not been pushed, so CI has not run on it. The command, the example engine and the `examples` job have
never been built on Linux or Windows.

### Traceability

- `82264a0` Design M005's programs and plan its first slice — M005/S01
- `0a84ad8` Add a groovespec command that prints a result as JSON — M005/S01; GG03
- `6f0bb53` Say what is wrong with a spec, and where — M005/S01; GG01, GG02, GG04
- `09866d9` Say what an engine needs to play a spec — M005/S02; GG07
- `a34206b` Show what a spec plays, bar by bar — M005/S02; GG05, GG06
- `6024683` Add an example engine that writes a MIDI file — M005/S03; GG08, GG09, GG10
- `ba6c43e` Document the programs and the library, and keep it true — M005/S04; GG11, GG12, GG13, GG14, GG15
- `8e5b20e` Draft three pieces, and check every example spec — M005/S05
- `461e6ec` Record the owner's approval of the three pieces — M005/S05; GG16

**Untraced commits:** none.

## Decisions

The contents of `M005-decisions.md`.

### 2026-12-24 — planning M005/S01, M005/S02, M005/S03

- **Q:** How should `groovespec show` print a long piece: identical bars in a row merged, or
  every bar? — **A:** Merge repeated bars, and note how many times they are repeated, so that
  the reader can count easily.
- **Q:** How should the example engine lay out the MIDI file: one track per lane, or one drum
  track? — **A:** One track per lane.
- **Q:** Is the design for the command and the example engine approved? — **A:** Approved; build
  M005, and pause at S05 to listen to the three pieces.
- **Decision:** one design covers S01 to S03 — **Why:** S02 and S03 reuse what S01 makes, and
  what the three look like is one question to the owner.
- **Decision:** S04 and S05 are bounded and get no design — **Why:** S04 configures checks that exist, and
  S05 is written in a language that exists. `vision.md` has the rules for both.
- **Decision:** S02 to S05 are planned at their boundaries — **Why:** their plans name code that
  the slices before them write.
- **Deferred to M005/S05:** does the owner approve each of the three pieces by ear? It waits until
  the example engine can write them as MIDI files.

### 2026-12-24 — executing M005/S01, M005/S02

Calls made without asking, where the approved design left a detail open.

- **Decision:** a declaration that is itself wrong is exit code 2, not 1 — **Why:** the spec has not been
  judged, so nothing can be said of it.
- **Decision:** `--bars` is refused for a spec with no meter and `--whole-notes` for one with a meter — **Why:**
  either would otherwise count something other than what it is called.
- **Decision:** in a piece where only some entries have a meter, a range counts bars and, in the entries
  without one, whole notes — **Why:** each heading says which it is, and a piece needs one count.
- **Decision:** a range that ends after the piece does is cut to it, and one that starts after it is refused —
  **Why:** the first still shows what was asked for.
- **Q:** (the owner, while S01 was being built) Raise issues against jk-standards for any gaps identified. —
  **A:** Three raised in that repository: an excuse should be able to name its document; a document root that is a file or
  does not exist is ignored in silence; a slice cannot record that it waits for something outside its ledger.

### 2026-12-24 — executing M005/S03

- **Decision:** the engine refuses, in its own words, a piece longer than 65,536 whole notes, times finer than
  1/2^31 of one, and more than 2^20 pulses of a lane in an entry — **Why:** a MIDI file has a greatest length, and
  playing live visits every pulse. A declaration cannot say any of these.
- **Decision:** `--bars` and `--whole-notes` are refused for a spec with an arrangement — **Why:** it has a length of
  its own, and ignoring the option would hide that.
- **Decision:** a note rings for a thirty-second, or until the lane's next one — **Why:** a drum has no length, and MIDI
  needs one.

### 2026-12-24 — executing M005/S04

- **Decision:** two pages, `docs/command.md` and `docs/library.md`, beside the README — **Why:** the README teaches the
  language, and one page for each reader keeps it to that. The guide of M006 and M007 builds on both.
- **Decision:** the README says that Poly was the first engine, and nothing of what it can play — **Why:** nothing here
  could tell when a sentence about another repository goes stale.
- **Decision:** the README is in the drift map and its blocks are generated, and claims and counts are not checked in
  it — **Why:** jk-standards takes only a directory as a document root. One of the issues raised there asks for this.
- **Decision:** the example engine fetches the library by its release, as another project would, with this repository's
  copy set in its place — **Why:** the build instructions shown to readers are then the ones that run.

### 2026-12-24 — executing M005/S05

- **Q:** (deferred from planning) Does the owner approve each of the three pieces, by ear? — **A:** Yes. "The hi-hat needs
  to be a bit louder in each case, but everything else sounds fine. Tempo is good, phasing sounds good. The club lacking
  variation in the 16 bar drop is totally fine."
- **Decision:** the hat was raised by about 4 dB in the drum sounds of the recordings, and the pieces were not changed — **Why:** a
  spec has accents and no volume, so how loud a drum is belongs to whatever plays it. The recordings and the script
  that makes them are not in the repository. The example engine's MIDI is unchanged.
- **For M006/S03:** the guide's own drums need a hat as clear as this, and good tempos to open the pieces at are 112 for
  phasing, 126 for the club track and 108 for polymetric, in quarter notes a minute.
- **Decision:** the specs in `examples/` go through both comparisons with Python, beside the conformance cases — **Why:** a piece
  that a chapter teaches must mean the same to both evaluators, for as long as it is there.
